/*
===========================================================================

  Copyright (c) 2025 LandSandBoat Dev Teams

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see http://www.gnu.org/licenses/

===========================================================================
*/

#include "test_engine.h"
#include "common/logging.h"
#include "common/lua.h"
#include "common/settings.h"
#include "common/tracy.h"
#include "common/xirand.h"
#include "enums/test_status.h"
#include "in_memory_sink.h"
#include "lua/lua_simulation.h"
#include "reporters/reporter_container.h"
#include "test_char.h"
#include "test_suite.h"

#include <chrono>
#include <fmt/ranges.h>
#include <format>
#include <sol/sol.hpp>
#include <utility>

#if defined(__SANITIZE_ADDRESS__)
#define XI_TEST_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define XI_TEST_ASAN 1
#endif
#endif

#if defined(XI_TEST_ASAN)
#include <array>
#include <atomic>
#include <cstdio>
#include <sanitizer/common_interface_defs.h>
#endif

namespace
{

// A seed drawn from the system entropy source, for runs without --seed.
auto freshSeed() -> uint64
{
    xirand::seed();
    return static_cast<uint64>(xirand::rng()());
}

#if defined(XI_TEST_ASAN)
// The test that is running, named in the sanitizer log before each report it causes
std::atomic<const TestSuite*> currentSuite = nullptr;
std::atomic<const TestCase*>  currentTest  = nullptr;

void writeCurrentTest()
{
    const auto* suite    = currentSuite.load();
    const auto* testCase = currentTest.load();
    if (suite == nullptr || testCase == nullptr)
    {
        return;
    }

    // Runs inside a sanitizer report, so no heap allocation
    std::array<char, 1024> line{};
    std::snprintf(line.data(), line.size(), "xi_test: in %s :: %s", suite->sourceFile().c_str(), testCase->name().c_str());
    __sanitizer_report_error_summary(line.data());
}
#endif

} // namespace

#if defined(XI_TEST_ASAN)
extern "C"
{
    // Sanitizer hooks, called before each ASAN and UBSan report
    void __asan_on_error()
    {
        writeCurrentTest();
    }

    void __ubsan_on_report()
    {
        writeCurrentTest();
    }
}
#endif

TestEngine::TestEngine(Application& application, TestConfig testConfig, std::unique_ptr<MapEngine> mapEngine, std::unique_ptr<WorldEngine> worldEngine)
: application_(application)
, scheduler_(application_.scheduler())
, mapEngine_(std::move(mapEngine))
, worldEngine_(std::move(worldEngine))
, mockManager_(std::make_unique<MockManager>())
, testConfig_(std::move(testConfig))
, reporters_(testConfig_.verbose, testConfig_.output)
{
    TestChar::clean();

    // LuaJIT only takes a function here, not a callable object.
    sol::protected_function::set_default_handler(
        sol::make_object(
            lua,
            sol::as_function(
                [scriptErrors = scriptErrors_](const sol::this_state state, const sol::object& error)
                {
                    const auto message = lua["tostring"](error).get<std::string>();
                    luaL_traceback(state, state, message.c_str(), 1);

                    return scriptErrors->emplace_back(sol::stack::pop<std::string>(state));
                })));

    // Unset specific settings that conflict with tests
    lua["xi"]["settings"]["main"]["NEW_CHARACTER_CUTSCENE"] = 0;
    lua["xi"]["settings"]["main"]["ALL_MAPS"]               = 0;

    // Initialize Lua environment after engines are ready
    luaEnvironment_ = std::make_unique<TestLuaEnvironment>(mockManager_.get());

    // Create simulation instance
    simulation_ = std::make_unique<CLuaSimulation>(mapEngine_.get(), testConfig_.loggerSink);

    // Assign simulation to xi.test.world
    lua["xi"]["test"]          = lua.create_table();
    lua["xi"]["test"]["world"] = simulation_.get();

    // Collect all test suites
    testCollector_ = std::make_unique<TestCollector>(testConfig_.filters, reporters_);
}

TestEngine::~TestEngine() = default;

auto TestEngine::executeTests() -> Task<bool>
{
    TracyZoneScoped;

    TestResults results;

    const auto runStartTime = std::chrono::steady_clock::now();

    // Execute all test suites
    const auto& rootSuite = testCollector_->rootSuite();
    for (const auto& suite : rootSuite.childSuites())
    {
        const HookContext baseContext{};
        auto              suiteResults = executeSuite(suite, baseContext);

        simulation_->cleanClients();
        reportScriptErrors(suite, "cleanup", suiteResults);

        results.total += suiteResults.total;
        results.passed += suiteResults.passed;
        results.failed += suiteResults.failed;

        // Stop on first failure unless keep-going is set
        if (suiteResults.failed > 0 && !testConfig_.keepGoing)
        {
            ShowError("Stopping test execution due to failure (use --keep-going to continue)");
            break;
        }
    }

    // Calculate total run duration
    const auto runEndTime    = std::chrono::steady_clock::now();
    const auto totalDuration = std::chrono::duration_cast<std::chrono::milliseconds>(runEndTime - runStartTime);

    reporters_.onRunComplete(totalDuration);

    co_return results.failed == 0;
}

auto TestEngine::executeSuite(const TestSuite& suite, HookContext context) -> TestResults
{
    TracyZoneScoped;
    TracyZoneString(suite.fullName());

    TestResults results;
    auto        suiteStartTime = std::chrono::steady_clock::now();

    // Notify reporters of suite start
    reporters_.onSuiteStart(suite);

    // Add this suite's before_each to the context (accumulates as we go down)
    if (suite.beforeEachFunc().valid())
    {
        size_t depth = context.beforeEachHooks.size();
        context.beforeEachHooks.push_back({ suite.beforeEachFunc(), suite.name(), depth });
    }

    // Add this suite's after_each to the context (at the front, so it runs before parent hooks)
    if (suite.afterEachFunc().valid())
    {
        size_t depth = context.beforeEachHooks.empty() ? 0 : context.beforeEachHooks.size() - 1; // Use before_each depth since after runs in reverse
        context.afterEachHooks.emplace_front(suite.afterEachFunc(), suite.name(), depth);
    }

    // Run setup once for the suite
    if (suite.setupFunc().valid())
    {
        // Players created in setup() should persist across tests
        simulation_->setSetupContext(true);

        suite.setupFunc()();
        simulation_->setSetupContext(false);

        if (reportScriptErrors(suite, "setup()", results))
        {
            return results; // Skip this suite if setup fails
        }
    }

    // Execute all test cases in this suite with accumulated hooks
    for (const auto& testCase : suite.testCases())
    {
        if (testCase.isSkipped())
        {
            results.total++;
            results.skipped++;

            // Notify reporters
            reporters_.onTestSkipped(suite, testCase);

            continue;
        }

        results.total++;

        if (executeTestCase(testCase, context, suite))
        {
            results.passed++;
        }
        else
        {
            results.failed++;

            // Stop on first failure unless keep-going is set
            if (!testConfig_.keepGoing)
            {
                DebugTest("Stopping suite execution due to test failure");
                break;
            }
        }
    }

    // Execute nested suites, passing down the accumulated context
    for (const auto& childSuite : suite.childSuites())
    {
        auto [total, passed, failed, skipped] = executeSuite(childSuite, context);
        results.total += total;
        results.passed += passed;
        results.failed += failed;
        results.skipped += skipped;

        // Stop on first failure unless keep-going is set
        if (failed > 0 && !testConfig_.keepGoing)
        {
            break;
        }
    }

    // Run teardown once for the suite
    if (suite.teardownFunc().valid())
    {
        DebugTestFmt("  Running teardown for {}", suite.name());
        suite.teardownFunc()();
        reportScriptErrors(suite, "teardown()", results);
    }

    // Calculate suite duration
    auto suiteEndTime  = std::chrono::steady_clock::now();
    auto suiteDuration = std::chrono::duration_cast<std::chrono::milliseconds>(suiteEndTime - suiteStartTime);

    // Notify reporters of suite end
    reporters_.onSuiteEnd(suite, suiteDuration);

    return results;
}

auto TestEngine::takeScriptErrors() const -> std::string
{
    const auto errors = fmt::format("{}", fmt::join(*scriptErrors_, "\n"));
    scriptErrors_->clear();

    return errors;
}

// Errors outside of a test count against its suite.
auto TestEngine::reportScriptErrors(const TestSuite& suite, const std::string& functionName, TestResults& results) const -> bool
{
    const auto errors = takeScriptErrors();
    if (errors.empty())
    {
        return false;
    }

    ShowErrorFmt("{} failed for {}: {}", functionName, suite.name(), errors);

    const TestResult failure{
        .suiteName    = suite.fullName(),
        .testName     = functionName,
        .status       = TestStatus::Failed,
        .duration     = std::chrono::milliseconds(0),
        .errorMessage = fmt::format("{} failed: {}", functionName, errors),
        .filePath     = suite.sourceFile()
    };

    // Since we don't have a TestCase for setup/teardown, we just report the result
    // without calling onTestStart
    reporters_.onTestEnd(failure);

    results.total++;
    results.failed++;

    return true;
}

auto TestEngine::executeTestCase(const TestCase& testCase, const HookContext& context, const TestSuite& suite) const -> bool
{
    TracyZoneScoped;
    TracyZoneString(fmt::format("{} :: {}", suite.fullName(), testCase.name()));

    // Notify reporters of test start
    reporters_.onTestStart(suite, testCase);

#if defined(XI_TEST_ASAN)
    currentSuite = &suite;
    currentTest  = &testCase;
#endif

    auto result = runTestCaseOnce(testCase, context, suite);

    // Re-run failing tests up to retryCount times. A test that fails then passes is flaky.
    std::vector<TestAttempt> attempts{ { result.status, result.duration, result.errorMessage } };

    size_t retries = 0;
    while (result.status == TestStatus::Failed && retries < testConfig_.retryCount)
    {
        retries++;
        DebugTestFmt("  Retrying failed test '{}' (attempt {}/{})", testCase.name(), retries, testConfig_.retryCount);
        result = runTestCaseOnce(testCase, context, suite);
        attempts.push_back({ result.status, result.duration, result.errorMessage });
    }

    result.retries = retries;
    result.flaky   = retries > 0 && result.status == TestStatus::Passed;
    if (retries > 0)
    {
        result.retryAttempts = std::move(attempts);
    }

#if defined(XI_TEST_ASAN)
    currentSuite = nullptr;
    currentTest  = nullptr;
#endif

    reporters_.onTestEnd(result);
    return result.status == TestStatus::Passed;
}

auto TestEngine::runTestCaseOnce(const TestCase& testCase, const HookContext& context, const TestSuite& suite) const -> TestResult
{
    TracyZoneScoped;
    TracyZoneString(fmt::format("{} :: {}", suite.fullName(), testCase.name()));

    // Track timing
    auto startTime = std::chrono::steady_clock::now();

    // Clean simulation state, reset PRNG seed and weather, and clear logs before each test
    DebugTestFmt("  Cleaning simulation state for test: {}", testCase.name());
    // One 64-bit seed per test, fixed by --seed or drawn fresh, so any failure can be rerun exactly.
    const auto testSeed = [&]() -> uint64
    {
        if (testConfig_.seed)
        {
            return *testConfig_.seed;
        }

        return freshSeed();
    }();
    simulation_->setSeed(testSeed);
    simulation_->resetWeather();
    testConfig_.loggerSink->clear();

    auto                     status = TestStatus::Passed;
    std::string              errorMessage;
    std::vector<std::string> logs;

    // Run all before hooks
    if (auto hookError = runBeforeHooks(context, testCase.name()))
    {
        errorMessage = *hookError;
        status       = TestStatus::Failed;
    }

    // Execute the test if before hooks passed
    if (status == TestStatus::Passed)
    {
        if (const auto& testFunc = testCase.testFunc())
        {
            sol::function_result testResult;
            try
            {
                testResult = (*testFunc)();
            }
            catch (const std::exception& e)
            {
                std::cerr << e.what() << '\n';
            }

            if (!testResult.valid())
            {
                sol::error err = testResult;
                errorMessage   = err.what();
                status         = TestStatus::Failed;
            }
        }
        else
        {
            // No test function means this was a loading/setup failure
            errorMessage = "Test loading or setup failed";
            status       = TestStatus::Failed;
        }
    }

    // Run all after hooks (even if test failed)
    runAfterHooks(context, testCase.name());

    if (const auto errors = takeScriptErrors(); status == TestStatus::Passed && !errors.empty())
    {
        errorMessage = fmt::format("Script error: {}", errors);
        status       = TestStatus::Failed;
    }

    mockManager_->restoreAll();
    simulation_->restoreSettings();

#if defined(XI_TEST_ASAN)
    // free lua-owned memory now so a stale pointer into it faults in this test, not a later one
    lua.collect_garbage();
    lua.collect_garbage();
#endif

    if (status == TestStatus::Failed)
    {
        errorMessage += fmt::format("\n  PRNG seed: {} (rerun with --seed {})", testSeed, testSeed);
    }

    // Always collect logs AFTER all execution (for verbose mode or failure)
    logs = testConfig_.loggerSink->logs();

    // Calculate duration
    auto endTime  = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);

    // Create test result
    return TestResult{
        .suiteName    = suite.fullName(),
        .testName     = testCase.name(),
        .status       = status,
        .duration     = duration,
        .errorMessage = errorMessage,
        .logs         = logs,
        .filePath     = suite.sourceFile()
    };
}

auto TestEngine::runBeforeHooks(const HookContext& context, const std::string& testName) const -> Maybe<std::string>
{
    TracyZoneScoped;

    if (context.beforeEachHooks.empty())
    {
        return std::nullopt;
    }

    DebugTest("========= SETUP =========");
    DebugTestFmt("  Executing {} before_each hooks for test: {}", context.beforeEachHooks.size(), testName);

    // Clean up any players from previous tests (but keep setup() players)
    simulation_->cleanClients(ClientScope::TestCase);

    for (size_t i = 0; i < context.beforeEachHooks.size(); ++i)
    {
        const auto& [func, suiteName, depth] = context.beforeEachHooks[i];
        DebugTestFmt("    Running before_each[{}] from suite '{}' (depth {})", i, suiteName, depth);

        if (auto result = func(); !result.valid())
        {
            sol::error err = result;
            ShowErrorFmt("    before_each[{}] from '{}' FAILED: {}", i, suiteName, err.what());
            DebugTest("======= END SETUP =======");
            return std::format("before_each from '{}' failed: {}", suiteName, err.what());
        }

        DebugTestFmt("    before_each[{}] from '{}' completed successfully", i, suiteName);
    }

    DebugTest("======= END SETUP =======");
    return std::nullopt;
}

void TestEngine::runAfterHooks(const HookContext& context, const std::string& testName) const
{
    TracyZoneScoped;

    if (context.afterEachHooks.empty())
    {
        return;
    }

    DebugTestFmt("======= TEARDOWN ========");
    DebugTestFmt("  Executing {} after_each hooks for test: {}", context.afterEachHooks.size(), testName);

    for (size_t i = 0; i < context.afterEachHooks.size(); ++i)
    {
        const auto& [func, suiteName, depth] = context.afterEachHooks[i];
        DebugTestFmt("    Running after_each[{}] from suite '{}' (depth {})", i, suiteName, depth);

        if (auto result = func(); !result.valid())
        {
            sol::error err = result;
            ShowErrorFmt("    after_each[{}] from '{}' failed: {}", i, suiteName, err.what());
        }
        else
        {
            DebugTestFmt("    after_each[{}] from '{}' completed successfully", i, suiteName);
        }
    }

    DebugTest("===== END TEARDOWN ======");
}
