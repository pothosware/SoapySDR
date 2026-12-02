// Copyright (c) 2026 Terry Reinert
// SPDX-License-Identifier: BSL-1.0

// Verify the default masked GPIO writes only modify bits selected by the mask.

#include <SoapySDR/Device.hpp>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

class GPIORegisterDevice : public SoapySDR::Device
{
public:
    std::map<std::string, unsigned> values;
    std::map<std::string, unsigned> dirs;

    using SoapySDR::Device::writeGPIO;
    using SoapySDR::Device::writeGPIODir;

    void writeGPIO(const std::string &bank, const unsigned value) override { values[bank] = value; }
    unsigned readGPIO(const std::string &bank) const override { return values.at(bank); }
    void writeGPIODir(const std::string &bank, const unsigned dir) override { dirs[bank] = dir; }
    unsigned readGPIODir(const std::string &bank) const override { return dirs.at(bank); }
};

static bool checkEqual(const char *what, const unsigned actual, const unsigned expected)
{
    if (actual == expected) return true;
    printf("FAIL: %s: got 0x%08x, expected 0x%08x\n", what, actual, expected);
    return false;
}

int main(void)
{
    GPIORegisterDevice device;
    bool ok = true;

    device.values["MAIN"] = 0xF0F0F0F0;
    device.writeGPIO("MAIN", 0xFFFFFFFF, 0x0000000F);
    ok &= checkEqual("writeGPIO sets only masked bits", device.values["MAIN"], 0xF0F0F0FF);

    device.writeGPIO("MAIN", 0x00000000, 0x000000F0);
    ok &= checkEqual("writeGPIO clears only masked bits", device.values["MAIN"], 0xF0F0F00F);

    device.dirs["MAIN"] = 0x00000000;
    device.writeGPIODir("MAIN", 0xFFFFFFFF, 0x00000100);
    ok &= checkEqual("writeGPIODir sets only masked bits", device.dirs["MAIN"], 0x00000100);

    device.dirs["MAIN"] = 0xFFFFFFFF;
    device.writeGPIODir("MAIN", 0x00000000, 0x00000100);
    ok &= checkEqual("writeGPIODir clears only masked bits", device.dirs["MAIN"], 0xFFFFFEFF);

    if (!ok) return EXIT_FAILURE;
    printf("DONE!\n");
    return EXIT_SUCCESS;
}
