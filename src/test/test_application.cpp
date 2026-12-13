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

#include "test_application.h"
#include "mock_socket.h"
#include "test_engine.h"

#include "common/database/database.h"
#include "common/settings.h"
#include "common/xi.h"
#include "map/map_networking.h"

#include <spdlog/async.h>

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <string>

namespace
{

auto appConfig() -> ApplicationConfig
{
    return ApplicationConfig{
        .serverName = "test",
        .arguments  = {
            ArgumentDefinition{
                .name        = "--keep-going",
                .description = "Continue as much as possible after an error or failure.",
                .type        = ArgumentType::Flag,
            },
            ArgumentDefinition{
                .name        = "--verbose",
                .description = "Verbose output of errors.",
                .type        = ArgumentType::Flag,
            },
            ArgumentDefinition{
                .name        = "--watch",
                .description = "Watch files for changes and re-run tests. (Not yet implemented)",
                .type        = ArgumentType::Flag,
            },
            ArgumentDefinition{
                .name        = "--tag",
                .description = "Only run tests with these #tags.",
                .type        = ArgumentType::Multiple,
            },
            ArgumentDefinition{
                .name        = "--no-tag",
                .description = "Do not run tests with these #tags, takes precedence over tags.",
                .type        = ArgumentType::Multiple,
            },
            ArgumentDefinition{
                .name        = "--file",
                .description = "Only run test files matching the regex pattern.",
                .type        = ArgumentType::Multiple,
            },
            ArgumentDefinition{
                .name        = "--no-file",
                .description = "Do not run test files matching the regex pattern, takes precedence over file.",
                .type        = ArgumentType::Multiple,
            },
            ArgumentDefinition{
                .name        = "--filter",
                .description = "Only run test names matching the regex pattern.",
                .type        = ArgumentType::Multiple,
            },
            ArgumentDefinition{
                .name        = "--no-filter",
                .description = "Do not run test names matching the regex pattern, takes precedence over filter.",
                .type        = ArgumentType::Multiple,
            },
            ArgumentDefinition{
                .name        = "--output",
                .description = "Output file for test results. Use .json extension for CTRF format.",
            },
            ArgumentDefinition{
                .name        = "--seed",
                .description = "Seed the PRNG with this value before every test, so runs repeat exactly. Failures print the seed they ran with.",
            },
            ArgumentDefinition{
                .name        = "--retry",
                .description = "Re-run each failing test up to this many times; a test that then passes is reported as flaky.",
            },
        },
    };
}

// Stop MariaDB from syncing to disk on every commit. The tests spend most of their time there.
// This affects the whole server, so restore the old value after the run.
auto disableCommitSync()
{
    constexpr uint32 noSync = 2;

    Maybe<uint32> previous;

    const auto rset = db::preparedStmt("SELECT @@GLOBAL.innodb_flush_log_at_trx_commit");
    FOR_DB_SINGLE_RESULT(rset)
    {
        const auto current = rset->get<uint32>(0);
        if (current != noSync)
        {
            if (db::preparedStmt("SET GLOBAL innodb_flush_log_at_trx_commit = ?", noSync))
            {
                previous = current;
            }
            else
            {
                ShowWarning("Could not set innodb_flush_log_at_trx_commit, tests will be slow. The database user needs the SUPER privilege.");
            }
        }
    }

    return xi::finally(
        [previous]()
        {
            if (previous)
            {
                db::preparedStmt("SET GLOBAL innodb_flush_log_at_trx_commit = ?", *previous);
            }
        });
}

} // namespace

TestApplication::TestApplication(const int argc, char** argv)
: Application(appConfig(), argc, argv)
, sink_(std::make_shared<InMemorySink>())
{
}

TestApplication::~TestApplication() = default;

auto TestApplication::createEngine() -> std::unique_ptr<Engine>
{
    // Required by Application, but initialized manually in run()
    return nullptr;
}

auto TestApplication::run() -> bool
{
    TracyZoneScoped;

    scheduler_.postToMainThread(
        [&]() -> Task<void>
        {
            // The test harness embeds both the world and map servers in this one process. Route their
            // IPC over inproc:// (a shared, in-process transport) instead of a TCP port.
            settings::set("network.ZMQ_TRANSPORT", std::string("inproc"));

            //
            // Prepare WorldEngine
            //

            auto worldEngine = std::make_unique<WorldEngine>(scheduler_, zmqService_, WorldEngine::EnableHTTPServer::No);

            worldEngine->onInitialize();

            //
            // Prepare MapEngine
            //

            MapConfig mapConfig{
                .isTestServer      = true,
                .lazyZones         = true,
                .controlledWeather = true,
            };
            auto mapEngine = std::make_unique<MapEngine>(*this, mapConfig);
            mapEngine->networking().setSocket(std::make_unique<MockSocket>());

            // We must ensure that mapEngine->init() is complete before we
            // try and construct TestEngine or run the tests
            scheduler_.blockOnMainThread(mapEngine->init());

            mapEngine->onInitialize();

            //
            // Prepare TestEngine with MapEngine and WorldEngine
            //

            size_t retryCount = 0;
            if (const auto retryArg = args().present<std::string>("--retry"))
            {
                int retryValue = 0;
                std::from_chars(retryArg->data(), retryArg->data() + retryArg->size(), retryValue);
                retryCount = static_cast<size_t>(std::max(0, retryValue));
            }

            Maybe<uint64> seed;
            if (const auto seedArg = args().present<std::string>("--seed"))
            {
                uint64      value      = 0;
                const auto* end        = seedArg->data() + seedArg->size();
                const auto [last, err] = std::from_chars(seedArg->data(), end, value);
                if (err != std::errc{} || last != end)
                {
                    // A mistyped seed must not silently run with seed 0.
                    ShowCriticalFmt("--seed expects a whole number, got '{}'", *seedArg);
                    success_ = false;
                    this->requestExit();
                    co_return;
                }
                seed = value;
            }

            TestConfig testConfig{
                .loggerSink = sink_,
                .verbose    = args().get<bool>("--verbose"),
                .output     = args().present<std::string>("--output").value_or(""),
                .keepGoing  = args().get<bool>("--keep-going"),
                .watch      = args().get<bool>("--watch"),
                .retryCount = retryCount,
                .seed       = seed,
                .filters    = {
                    .includePatterns = args().get<std::vector<std::string>>("--file"),
                    .excludePatterns = args().get<std::vector<std::string>>("--no-file"),
                    .includeFilters  = args().get<std::vector<std::string>>("--filter"),
                    .excludeFilters  = args().get<std::vector<std::string>>("--no-filter"),
                    .includeTags     = args().get<std::vector<std::string>>("--tag"),
                    .excludeTags     = args().get<std::vector<std::string>>("--no-tag"),
                },
            };

            const auto restoreCommitSync = disableCommitSync();

            engine_ = std::make_unique<TestEngine>(*this, std::move(testConfig), std::move(mapEngine), std::move(worldEngine));

            // From this point, every logging statements end up in the in-memory sink
            // Print to stderr directly if needed
            captureLogger();

            // Record the result and exit through the normal path so main() can run
            // lua_cleanup() before the process tears down.
            success_ = co_await static_cast<TestEngine*>(engine_.get())->executeTests();
            this->requestExit();
        });

    try
    {
        scheduler_.run(); // blocks
    }
    catch (const std::exception& e)
    {
        ShowCriticalFmt("Fatal Exception: {}", e.what());
        success_ = false;
    }

    return success_;
}

// Replace all loggers sinks with the in-memory sink
void TestApplication::captureLogger() const
{
    const auto loggerNames = std::vector<std::string>{
        "critical", "error", "lua", "warn", "info", "debug", "trace"
    };

    // spdlog blows up if we don't!
    spdlog::shutdown();

    // Re-register all loggers as SYNCHRONOUS loggers with only our in-memory sink
    // This ensures all logs are immediately written to the sink
    for (const auto& name : loggerNames)
    {
        const auto logger = std::make_shared<spdlog::logger>(name, sink_);
        logger->set_level(spdlog::level::trace);
        spdlog::register_logger(logger);
    }

    // The loggers were just dropped and re-created, so the lock-free loggerFor cache now holds
    // dangling pointers. Re-resolve it before anything logs again.
    logging::RefreshLoggerCache();

    logging::SetPattern(settings::get<std::string>("test.PATTERN"));
}
