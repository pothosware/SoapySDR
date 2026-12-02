// Copyright (c) 2026 Terry Reinert
// SPDX-License-Identifier: BSL-1.0

// Verify that C API wrappers forward to the matching C++ Device methods.

#include <SoapySDR/Device.h>
#include <SoapySDR/Device.hpp>
#include <SoapySDR/Registry.hpp>
#include <SoapySDR/Version.hpp>
#include <complex>
#include <cstdio>
#include <cstdlib>

class RecordingDevice : public SoapySDR::Device
{
public:
    bool iqBalanceModeSet = false;
    bool iqBalanceModeValue = false;
    bool iqBalanceSet = false;

    void setIQBalanceMode(const int, const size_t, const bool automatic) override
    {
        iqBalanceModeSet = true;
        iqBalanceModeValue = automatic;
    }

    void setIQBalance(const int, const size_t, const std::complex<double> &) override
    {
        iqBalanceSet = true;
    }
};

static SoapySDR::KwargsList findRecording(const SoapySDR::Kwargs &)
{
    return {{{"driver", "recording"}}};
}

static SoapySDR::Device *makeRecording(const SoapySDR::Kwargs &)
{
    return new RecordingDevice();
}

static SoapySDR::Registry registerRecording("recording", &findRecording, &makeRecording, SOAPY_SDR_ABI_VERSION);

static bool checkSetIQBalanceMode(void)
{
    SoapySDRDevice *cDevice = SoapySDRDevice_makeStrArgs("driver=recording");
    if (cDevice == nullptr)
    {
        printf("FAIL: make recording device: %s\n", SoapySDRDevice_lastError());
        return false;
    }

    auto *device = reinterpret_cast<RecordingDevice *>(cDevice);
    const int ret = SoapySDRDevice_setIQBalanceMode(cDevice, SOAPY_SDR_RX, 0, true);
    const bool ok = ret == 0 &&
        device->iqBalanceModeSet &&
        device->iqBalanceModeValue &&
        !device->iqBalanceSet;
    if (!ok)
    {
        printf("FAIL: SoapySDRDevice_setIQBalanceMode: ret=%d modeSet=%d modeValue=%d balanceSet=%d\n",
            ret, device->iqBalanceModeSet, device->iqBalanceModeValue, device->iqBalanceSet);
    }

    SoapySDRDevice_unmake(cDevice);
    return ok;
}

int main(void)
{
    if (!checkSetIQBalanceMode()) return EXIT_FAILURE;
    printf("DONE!\n");
    return EXIT_SUCCESS;
}
