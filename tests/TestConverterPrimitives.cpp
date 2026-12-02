// Copyright (c) 2026 Terry Reinert
// SPDX-License-Identifier: BSL-1.0

#include <SoapySDR/ConverterPrimitives.hpp>
#include <SoapySDR/ConverterRegistry.hpp>
#include <SoapySDR/Formats.hpp>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <limits>

#define check_equal(x, y) \
    printf("  Check %s == %s ... ", #x, #y); \
    if ((x) != (y)) \
    { \
        printf("FAIL\n"); \
        std::cout << "  -> " << +(x) << " != " << +(y) << std::endl; \
        return EXIT_FAILURE; \
    } \
    else printf("PASS\n")

static int checkFloatToIntegerSaturation(void)
{
    printf("Check float to integer at and beyond full scale:\n");
    check_equal(SoapySDR::F32toS32(1.0f), INT32_MAX);
    check_equal(SoapySDR::F32toS32(-1.0f), INT32_MIN);
    check_equal(SoapySDR::F32toS16(1.0f), INT16_MAX);
    check_equal(SoapySDR::F32toS16(-1.0f), INT16_MIN);
    check_equal(SoapySDR::F32toS16(1.5f), INT16_MAX);
    check_equal(SoapySDR::F32toS16(-1.5f), INT16_MIN);
    check_equal(SoapySDR::F32toS8(1.0f), INT8_MAX);
    check_equal(SoapySDR::F32toS8(-2.0f), INT8_MIN);
    check_equal(SoapySDR::F32toU16(1.0f), UINT16_MAX);
    check_equal(SoapySDR::F32toU16(-1.0f), 0);
    check_equal(SoapySDR::F32toU8(1.0f), UINT8_MAX);
    check_equal(SoapySDR::F32toU8(-1.0f), 0);

    printf("Check non-finite float to integer:\n");
    const float inf = std::numeric_limits<float>::infinity();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    check_equal(SoapySDR::F32toS16(inf), INT16_MAX);
    check_equal(SoapySDR::F32toS16(-inf), INT16_MIN);
    check_equal(SoapySDR::F32toS16(nan), 0);
    check_equal(SoapySDR::F32toS32(nan), 0);
    check_equal(SoapySDR::F32toS8(nan), 0);
    check_equal(SoapySDR::F32toU16(nan), 32768);

    printf("Check float to integer within range is unchanged:\n");
    check_equal(SoapySDR::F32toS16(0.0f), 0);
    check_equal(SoapySDR::F32toS16(0.5f), 16384);
    check_equal(SoapySDR::F32toS16(-0.5f), -16384);
    check_equal(SoapySDR::F32toS8(0.25f), 32);
    check_equal(SoapySDR::F32toU16(0.0f), 32768);
    return EXIT_SUCCESS;
}

static int checkRegisteredConverters(void)
{
    printf("Check CF32 to CS16 converter saturates full scale:\n");
    const float cf32[2] = {1.0f, -1.0f};
    int16_t cs16[2] = {0, 0};
    SoapySDR::ConverterRegistry::getFunction(SOAPY_SDR_CF32, SOAPY_SDR_CS16)(cf32, cs16, 1, 1.0);
    check_equal(cs16[0], INT16_MAX);
    check_equal(cs16[1], INT16_MIN);

    return EXIT_SUCCESS;
}

int main(void)
{
    if (checkFloatToIntegerSaturation() != EXIT_SUCCESS) return EXIT_FAILURE;
    if (checkRegisteredConverters() != EXIT_SUCCESS) return EXIT_FAILURE;
    printf("DONE!\n");
    return EXIT_SUCCESS;
}
