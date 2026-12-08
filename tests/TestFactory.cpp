// Copyright (c) 2026 Terry Reinert
// SPDX-License-Identifier: BSL-1.0

// Verify Device::enumerate/make caching and parallel make cleanup,
// using in-process drivers that count their find/make calls.

#include <SoapySDR/Device.hpp>
#include <SoapySDR/Registry.hpp>
#include <SoapySDR/Version.hpp>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <stdexcept>
#include <thread>

static std::atomic<int> findCalls{0};
static std::atomic<int> makeCalls{0};
static std::atomic<int> liveDevices{0};

class CountedDevice : public SoapySDR::Device
{
public:
    CountedDevice(void) { liveDevices++; }
    ~CountedDevice(void) override { liveDevices--; }
};

static SoapySDR::Device *slowMake(const SoapySDR::Kwargs &)
{
    makeCalls++;
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    return new CountedDevice();
}

//a driver that enumerates one device and takes a while to open it
static SoapySDR::KwargsList findCounting(const SoapySDR::Kwargs &)
{
    findCalls++;
    return {{{"serial", "1234"}}};
}
static SoapySDR::Registry registerCounting("counting", &findCounting, &slowMake, SOAPY_SDR_ABI_VERSION);

//a driver that enumerates nothing: each make opens a new device
static SoapySDR::KwargsList findNothing(const SoapySDR::Kwargs &) { return {}; }
static SoapySDR::Registry registerUnlisted("unlisted", &findNothing, &slowMake, SOAPY_SDR_ABI_VERSION);

//a driver whose make always fails immediately
static SoapySDR::Device *failingMake(const SoapySDR::Kwargs &)
{
    throw std::runtime_error("failing driver");
}
static SoapySDR::Registry registerFailing("failing", &findNothing, &failingMake, SOAPY_SDR_ABI_VERSION);

#define CHECK(cond) do { if (!(cond)) { printf("FAIL: %s (line %d)\n", #cond, __LINE__); return false; } } while (0)

static bool checkEnumerateCache(void)
{
    printf("Check repeated enumerate is served from the cache...\n");
    findCalls = 0;
    SoapySDR::Device::enumerate("driver=counting");
    SoapySDR::Device::enumerate("driver=counting");
    CHECK(findCalls == 1);

    std::this_thread::sleep_for(std::chrono::milliseconds(1100));
    SoapySDR::Device::enumerate("driver=counting");
    CHECK(findCalls == 2);
    return true;
}

static bool checkConcurrentMakeSharesDevice(void)
{
    printf("Check concurrent make of one enumerated device opens it once...\n");
    makeCalls = 0;
    auto first = std::async(std::launch::async, []{ return SoapySDR::Device::make("driver=counting"); });
    auto second = std::async(std::launch::async, []{ return SoapySDR::Device::make("driver=counting"); });
    SoapySDR::Device *a = first.get();
    SoapySDR::Device *b = second.get();
    CHECK(a == b);
    CHECK(makeCalls == 1);
    CHECK(liveDevices == 1);

    //the table holds the shared device until both references are released
    SoapySDR::Device *c = SoapySDR::Device::make("driver=counting");
    CHECK(c == a);
    SoapySDR::Device::unmake(a);
    SoapySDR::Device::unmake(b);
    SoapySDR::Device::unmake(c);
    CHECK(liveDevices == 0);
    return true;
}

static bool checkConcurrentMakeWithoutEnumeration(void)
{
    printf("Check concurrent make without enumeration results opens separate devices...\n");
    makeCalls = 0;
    auto first = std::async(std::launch::async, []{ return SoapySDR::Device::make("driver=unlisted"); });
    auto second = std::async(std::launch::async, []{ return SoapySDR::Device::make("driver=unlisted"); });
    SoapySDR::Device *a = first.get();
    SoapySDR::Device *b = second.get();
    CHECK(a != b);
    CHECK(makeCalls == 2);
    SoapySDR::Device::unmake(a);
    SoapySDR::Device::unmake(b);
    CHECK(liveDevices == 0);
    return true;
}

static bool checkParallelMakeCleansUpOnFailure(void)
{
    printf("Check parallel make unmakes every opened device when one fails...\n");
    SoapySDR::KwargsList argsList = {
        {{"driver", "unlisted"}},
        {{"driver", "failing"}},
        {{"driver", "unlisted"}},
    };
    bool threw = false;
    try { SoapySDR::Device::make(argsList); }
    catch (const std::runtime_error &) { threw = true; }
    CHECK(threw);
    CHECK(liveDevices == 0);
    return true;
}

int main(void)
{
    if (!checkEnumerateCache()) return EXIT_FAILURE;
    if (!checkConcurrentMakeSharesDevice()) return EXIT_FAILURE;
    if (!checkConcurrentMakeWithoutEnumeration()) return EXIT_FAILURE;
    if (!checkParallelMakeCleansUpOnFailure()) return EXIT_FAILURE;
    printf("DONE!\n");
    return EXIT_SUCCESS;
}
