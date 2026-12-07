// Copyright (c) 2026 Terry Reinert
// SPDX-License-Identifier: BSL-1.0

// Exercise the device and converter registries from several threads at once.
// This passes in a normal build; under -fsanitize=thread it detects unsynchronized access.

#include <SoapySDR/ConverterRegistry.hpp>
#include <SoapySDR/Formats.hpp>
#include <SoapySDR/Registry.hpp>
#include <SoapySDR/Version.hpp>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

static SoapySDR::KwargsList findNothing(const SoapySDR::Kwargs &) { return {}; }
static SoapySDR::Device *makeNothing(const SoapySDR::Kwargs &) { return nullptr; }
static void convertNothing(const void *, void *, const size_t, const double) {}

static const int ITERATIONS = 2000;

static void churnDeviceRegistry(void)
{
    for (int i = 0; i < ITERATIONS; i++)
    {
        //mimics a module registering on load and unregistering on unload
        auto *entry = new SoapySDR::Registry("churn", &findNothing, &makeNothing, SOAPY_SDR_ABI_VERSION);
        delete entry;
    }
}

static void readDeviceRegistry(std::atomic<bool> &done)
{
    while (!done)
    {
        SoapySDR::Registry::listFindFunctions();
        SoapySDR::Registry::listMakeFunctions();
    }
}

static void registerConverters(void)
{
    for (int i = 0; i < ITERATIONS; i++)
    {
        const std::string target = "TEST" + std::to_string(i);
        SoapySDR::ConverterRegistry entry(SOAPY_SDR_CF32, target, SoapySDR::ConverterRegistry::CUSTOM, &convertNothing);
    }
}

static void readConverters(std::atomic<bool> &done)
{
    while (!done)
    {
        SoapySDR::ConverterRegistry::getFunction(SOAPY_SDR_CF32, SOAPY_SDR_CS16);
        SoapySDR::ConverterRegistry::listTargetFormats(SOAPY_SDR_CF32);
        SoapySDR::ConverterRegistry::listAvailableSourceFormats();
    }
}

int main(void)
{
    //load the default converters before the threads start
    SoapySDR::ConverterRegistry::listAvailableSourceFormats();

    std::atomic<bool> done{false};
    std::thread deviceReader(readDeviceRegistry, std::ref(done));
    std::thread converterReader(readConverters, std::ref(done));
    std::thread deviceWriter(churnDeviceRegistry);
    std::thread converterWriter(registerConverters);
    deviceWriter.join();
    converterWriter.join();
    done = true;
    deviceReader.join();
    converterReader.join();

    if (SoapySDR::ConverterRegistry::listTargetFormats(SOAPY_SDR_CF32).size() < size_t(ITERATIONS))
    {
        printf("FAIL: converter registrations were lost\n");
        return EXIT_FAILURE;
    }
    printf("DONE!\n");
    return EXIT_SUCCESS;
}
