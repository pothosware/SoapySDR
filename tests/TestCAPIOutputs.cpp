// Copyright (c) 2026 Terry Reinert
// SPDX-License-Identifier: BSL-1.0

// Check that C API output arrays are complete, safe to clear and not leaked
// on error paths. Run under AddressSanitizer to catch leaks.

#include <SoapySDR/Device.h>
#include <SoapySDR/Device.hpp>
#include <SoapySDR/Modules.h>
#include <SoapySDR/Registry.hpp>
#include <SoapySDR/Types.h>
#include <SoapySDR/Version.hpp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>

//a device whose setting has more option names than options
class SettingsDevice : public SoapySDR::Device
{
public:
    SoapySDR::ArgInfoList getSettingInfo(void) const override
    {
        SoapySDR::ArgInfo info;
        info.key = "mode";
        info.options = {"a"};
        info.optionNames = {"Mode A", "Mode B", "Mode C"};

        SoapySDR::ArgInfo shortNames;
        shortNames.key = "rate";
        shortNames.options = {"1", "2"};
        shortNames.optionNames = {"One"};
        return {info, shortNames};
    }
};

static SoapySDR::KwargsList findNothing(const SoapySDR::Kwargs &) { return {}; }
static SoapySDR::Device *makeSettings(const SoapySDR::Kwargs &) { return new SettingsDevice(); }
static SoapySDR::Registry registerSettings("capisettings", &findNothing, &makeSettings, SOAPY_SDR_ABI_VERSION);

static SoapySDR::Device *failingMake(const SoapySDR::Kwargs &)
{
    throw std::runtime_error("failing driver");
}
static SoapySDR::Registry registerFailing("capifailing", &findNothing, &failingMake, SOAPY_SDR_ABI_VERSION);

#define CHECK(cond) do { if (!(cond)) { printf("FAIL: %s (line %d)\n", #cond, __LINE__); return false; } } while (0)

static bool checkOptionNames(void)
{
    printf("Check option names are trimmed or padded to the option count...\n");
    auto device = SoapySDRDevice_makeStrArgs("driver=capisettings");
    CHECK(device != nullptr);

    size_t length = 0;
    auto infos = SoapySDRDevice_getSettingInfo(device, &length);
    CHECK(length == 2);

    CHECK(infos[0].numOptions == 1);
    CHECK(std::strcmp(infos[0].optionNames[0], "Mode A") == 0);

    CHECK(infos[1].numOptions == 2);
    CHECK(std::strcmp(infos[1].optionNames[0], "One") == 0);
    CHECK(infos[1].optionNames[1] == nullptr);

    SoapySDRArgInfoList_clear(infos, length);
    CHECK(SoapySDRDevice_unmake(device) == 0);
    return true;
}

static bool checkClearWithoutArrays(void)
{
    printf("Check clearing an ArgInfo whose option arrays are NULL...\n");
    SoapySDRArgInfo info;
    std::memset(&info, 0, sizeof(info));
    info.numOptions = 2;
    SoapySDRArgInfo_clear(&info);
    CHECK(info.numOptions == 0);

    char **strs = nullptr;
    SoapySDRStrings_clear(&strs, 3);
    CHECK(strs == nullptr);
    return true;
}

static bool checkFailedMakeList(void)
{
    printf("Check a failed parallel make returns NULL without leaking...\n");
    const char *args[] = {"driver=capisettings", "driver=capifailing"};
    auto devices = SoapySDRDevice_make_listStrArgs(args, 2);
    CHECK(devices == nullptr);
    CHECK(std::strlen(SoapySDRDevice_lastError()) > 0);

    SoapySDRKwargs kwargs[1];
    std::memset(kwargs, 0, sizeof(kwargs));
    SoapySDRKwargs_set(&kwargs[0], "driver", "capifailing");
    devices = SoapySDRDevice_make_list(kwargs, 1);
    SoapySDRKwargs_clear(&kwargs[0]);
    CHECK(devices == nullptr);
    return true;
}

static bool checkModuleListLength(void)
{
    printf("Check module list functions set the length...\n");
    size_t length = 12345;
    auto paths = SoapySDR_listModulesPath("/nonexistent-soapysdr-test-path", &length);
    CHECK(length == 0);
    SoapySDRStrings_clear(&paths, length);
    return true;
}

int main(void)
{
    bool ok = true;
    ok = checkOptionNames() && ok;
    ok = checkClearWithoutArrays() && ok;
    ok = checkFailedMakeList() && ok;
    ok = checkModuleListLength() && ok;
    printf(ok ? "DONE!\n" : "FAILED\n");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
