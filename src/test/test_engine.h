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

#pragma once

#include "common/application.h"
#include "common/scheduler/scheduler.h"
#include "common/types/maybe.h"
#include "in_memory_sink.h"
#include "map/map_engine.h"
#include "mock_manager.h"
#include "reporters/reporter_container.h"
#include "test_collector.h"
#include "test_lua_environment.h"
#include "world/world_engine.h"
#include <deque>
#include <memory>
#include <vector>

#ifndef _WIN32
#include <sys/resource.h>
#endif

class CLuaSimulation;

struct TestConfig
{
    std::shared_ptr<InMemorySink> loggerSink;
    bool                          verbose{ false };
    std::string                   output;
    bool                          keepGoing{ false };
    bool                          watch{ false };
    size_t                        retryCount{ 0 };
    Maybe<uint64>                 seed; // fixed PRNG seed for every test (--seed); a fresh one per test when unset
    FilterConfig                  filters;
};

struct TestResults
{
    size_t total{ 0 };
    size_t passed{ 0 };
    size_t failed{ 0 };
    size_t skipped{ 0 };
};

struct HookInfo
{
    sol::protected_function func;
    std::string             suiteName;
    size_t                  depth;
};

struct HookContext
{
    std::vector<HookInfo> beforeEachHooks;
    std::deque<HookInfo>  afterEachHooks;
};

class TestEngine final : public Engine
{
public:
    TestEngine(Application& application, TestConfig testConfig, std::unique_ptr<MapEngine> mapEngine, std::unique_ptr<WorldEngine> worldEngine);
    ~TestEngine() override;

    DISALLOW_COPY_AND_MOVE(TestEngine);

    auto executeTests() -> Task<bool>;

private:
    auto executeSuite(const TestSuite& suite, HookContext context) -> TestResults;
    auto takeScriptErrors() const -> std::string;
    auto reportScriptErrors(const TestSuite& suite, const std::string& functionName, TestResults& results) const -> bool;
    auto executeTestCase(const TestCase& testCase, const HookContext& context, const TestSuite& suite) const -> bool;
    auto runTestCaseOnce(const TestCase& testCase, const HookContext& context, const TestSuite& suite) const -> TestResult;
    auto runBeforeHooks(const HookContext& context, const std::string& testName) const -> Maybe<std::string>;
    void runAfterHooks(const HookContext& context, const std::string& testName) const;

    // Every error a script raises, even when the server only logs it.
    std::shared_ptr<std::vector<std::string>> scriptErrors_{ std::make_shared<std::vector<std::string>>() };

    Application&                        application_;
    Scheduler&                          scheduler_;
    std::unique_ptr<MapEngine>          mapEngine_;
    std::unique_ptr<WorldEngine>        worldEngine_;
    std::unique_ptr<MockManager>        mockManager_;
    TestConfig                          testConfig_;
    ReporterContainer                   reporters_;
    std::unique_ptr<TestLuaEnvironment> luaEnvironment_;
    std::unique_ptr<TestCollector>      testCollector_;
    std::unique_ptr<CLuaSimulation>     simulation_;
};
