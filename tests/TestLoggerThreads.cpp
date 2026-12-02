// Copyright (c) 2026 Terry Reinert
// SPDX-License-Identifier: BSL-1.0

// Check log filtering for streaming status indicators, and that logging from
// several threads while the handler and level change is free of data races
// (run under -fsanitize=thread for the latter).

#include <SoapySDR/Logger.hpp>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>

static std::atomic<int> ssiMessages{0};
static std::atomic<int> handlerCalls{0};

static void countingHandler(const SoapySDRLogLevel logLevel, const char *message)
{
    handlerCalls++;
    if (logLevel == SOAPY_SDR_SSI && std::strcmp(message, "O") == 0) ssiMessages++;
}

static void otherHandler(const SoapySDRLogLevel, const char *)
{
    handlerCalls++;
}

#define CHECK(cond) do { if (!(cond)) { printf("FAIL: %s (line %d)\n", #cond, __LINE__); return false; } } while (0)

static bool checkSSIPassesLevel(void)
{
    printf("Check SSI messages pass any log level through log and logf...\n");
    SoapySDR::registerLogHandler(&countingHandler);
    SoapySDR::setLogLevel(SOAPY_SDR_FATAL);
    ssiMessages = 0;
    handlerCalls = 0;

    SoapySDR::log(SOAPY_SDR_SSI, "O");
    SoapySDR::logf(SOAPY_SDR_SSI, "%s", "O");
    SoapySDR_logf(SOAPY_SDR_SSI, "%c", 'O');
    SoapySDR::logf(SOAPY_SDR_INFO, "dropped %d", 1);

    SoapySDR::registerLogHandler(nullptr);
    SoapySDR::setLogLevel(SOAPY_SDR_INFO);
    CHECK(ssiMessages == 3);
    CHECK(handlerCalls == 3);
    return true;
}

static bool checkConcurrentChanges(void)
{
    printf("Check logging while the handler and level change...\n");
    std::atomic<bool> running{true};
    handlerCalls = 0;
    SoapySDR::registerLogHandler(&countingHandler);

    std::vector<std::thread> loggers;
    for (int t = 0; t < 4; t++)
    {
        loggers.emplace_back([&running]{
            while (running) SoapySDR::logf(SOAPY_SDR_WARNING, "thread message %d", 1);
        });
    }

    for (int i = 0; i < 2000; i++)
    {
        SoapySDR::registerLogHandler((i % 2) ? &otherHandler : &countingHandler);
        SoapySDR::setLogLevel((i % 3) ? SOAPY_SDR_INFO : SOAPY_SDR_ERROR);
    }
    running = false;
    for (auto &t : loggers) t.join();

    SoapySDR::registerLogHandler(nullptr);
    SoapySDR::setLogLevel(SOAPY_SDR_INFO);
    CHECK(handlerCalls > 0);
    return true;
}

int main(void)
{
    bool ok = checkSSIPassesLevel();
    ok = checkConcurrentChanges() && ok;
    printf(ok ? "DONE!\n" : "FAILED\n");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
