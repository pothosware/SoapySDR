// Copyright (c) 2026 Terry Reinert
// SPDX-License-Identifier: BSL-1.0

#include <SoapySDR/ConverterPrimitives.hpp>
#include <SoapySDR/ConverterRegistry.hpp>
#include <SoapySDR/Formats.hpp>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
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

    printf("Check U16 to S8 converter keeps zero at zero when scaled:\n");
    const uint16_t u16[3] = {32768, 65535, 0};
    int8_t s8[3] = {1, 1, 1};
    SoapySDR::ConverterRegistry::getFunction(SOAPY_SDR_U16, SOAPY_SDR_S8)(u16, s8, 3, 0.5);
    check_equal(s8[0], 0);
    check_equal(s8[1], 63);
    check_equal(s8[2], -64);

    printf("Check CU16 to CS8 converter keeps zero at zero when scaled:\n");
    const uint16_t cu16[2] = {32768, 32768};
    int8_t cs8[2] = {1, 1};
    SoapySDR::ConverterRegistry::getFunction(SOAPY_SDR_CU16, SOAPY_SDR_CS8)(cu16, cs8, 1, 0.5);
    check_equal(cs8[0], 0);
    check_equal(cs8[1], 0);
    return EXIT_SUCCESS;
}

struct IntFormat
{
    const char *real;
    const char *complex;
    int bits;
    bool isSigned;
};

static const IntFormat intFormats[] = {
    {SOAPY_SDR_S32, SOAPY_SDR_CS32, 32, true},
    {SOAPY_SDR_S16, SOAPY_SDR_CS16, 16, true},
    {SOAPY_SDR_U16, SOAPY_SDR_CU16, 16, false},
    {SOAPY_SDR_S8, SOAPY_SDR_CS8, 8, true},
    {SOAPY_SDR_U8, SOAPY_SDR_CU8, 8, false},
};

static int64_t offsetOf(const IntFormat &f) { return f.isSigned ? 0 : (int64_t(1) << (f.bits - 1)); }

static int64_t loadSample(const IntFormat &f, const std::vector<uint8_t> &buf, const size_t i)
{
    switch (f.bits)
    {
    case 32: { int32_t v; std::memcpy(&v, &buf[i*4], 4); return v; }
    case 16: if (f.isSigned) { int16_t v; std::memcpy(&v, &buf[i*2], 2); return v; } else { uint16_t v; std::memcpy(&v, &buf[i*2], 2); return v; }
    default: return f.isSigned ? int64_t(int8_t(buf[i])) : int64_t(buf[i]);
    }
}

static void storeSample(const IntFormat &f, std::vector<uint8_t> &buf, const size_t i, const int64_t raw)
{
    switch (f.bits)
    {
    case 32: { const int32_t v = int32_t(raw); std::memcpy(&buf[i*4], &v, 4); break; }
    case 16: { const uint16_t v = uint16_t(raw); std::memcpy(&buf[i*2], &v, 2); break; }
    default: buf[i] = uint8_t(raw);
    }
}

// Signed value scaled to the destination width, clamped, truncated toward zero, re-offset.
static int64_t expectedSample(const IntFormat &src, const IntFormat &dst, const int64_t signedIn, const double scaler)
{
    const double scaled = double(signedIn) * scaler * std::ldexp(1.0, dst.bits - src.bits);
    const double hi = std::ldexp(1.0, dst.bits - 1) - 1;
    const double lo = -std::ldexp(1.0, dst.bits - 1);
    return int64_t(std::trunc(std::fmin(std::fmax(scaled, lo), hi))) + offsetOf(dst);
}

static int checkScaledIntegerPair(const IntFormat &src, const IntFormat &dst, const bool complex, const double scaler)
{
    const std::string srcFmt = complex ? src.complex : src.real;
    const std::string dstFmt = complex ? dst.complex : dst.real;
    SoapySDR::ConverterRegistry::ConverterFunction fn = nullptr;
    try { fn = SoapySDR::ConverterRegistry::getFunction(srcFmt, dstFmt); }
    catch (const std::exception &) { return EXIT_SUCCESS; } // pair not provided

    const int64_t full = int64_t(1) << (src.bits - 1);
    const std::vector<int64_t> signedIn = {0, full - 1, -full, full / 4, -full / 4};
    const size_t n = signedIn.size();
    std::vector<uint8_t> in(n * src.bits / 8), out(n * dst.bits / 8, 0xA5);
    for (size_t i = 0; i < n; i++) storeSample(src, in, i, signedIn[i] + offsetOf(src));

    fn(in.data(), out.data(), complex ? n / 2 : n, scaler);

    for (size_t i = 0; i < (complex ? n / 2 * 2 : n); i++)
    {
        const int64_t got = loadSample(dst, out, i);
        const int64_t want = expectedSample(src, dst, signedIn[i], scaler);
        if (got != want)
        {
            printf("  FAIL %s -> %s scaler %g: input %lld gave %lld, expected %lld\n", srcFmt.c_str(), dstFmt.c_str(),
                scaler, (long long)(signedIn[i] + offsetOf(src)), (long long)got, (long long)want);
            return EXIT_FAILURE;
        }
    }
    return EXIT_SUCCESS;
}

static int checkScaledIntegerConverters(void)
{
    printf("Check scaled integer converters saturate and keep zero at zero:\n");
    int result = EXIT_SUCCESS;
    for (const auto &src : intFormats)
        for (const auto &dst : intFormats)
            for (const bool complex : {false, true})
                for (const double scaler : {2.0, 0.5})
                    if (checkScaledIntegerPair(src, dst, complex, scaler) != EXIT_SUCCESS) result = EXIT_FAILURE;
    if (result == EXIT_SUCCESS) printf("  PASS\n");
    return result;
}

int main(void)
{
    if (checkFloatToIntegerSaturation() != EXIT_SUCCESS) return EXIT_FAILURE;
    if (checkRegisteredConverters() != EXIT_SUCCESS) return EXIT_FAILURE;
    if (checkScaledIntegerConverters() != EXIT_SUCCESS) return EXIT_FAILURE;
    printf("DONE!\n");
    return EXIT_SUCCESS;
}
