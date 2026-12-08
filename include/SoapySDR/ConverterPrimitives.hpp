///
/// \file SoapySDR/ConverterPrimatives.hpp
///
/// inline Soapy real format Converter Primitives.
///
/// \copyright
/// Copyright (c) 2017-2018 Coburn Wightman
/// SPDX-License-Identifier: BSL-1.0
///

#pragma once
#include <stdint.h>
#include <limits>

namespace SoapySDR
{
  
const uint32_t U32_ZERO_OFFSET = uint32_t(1<<31);
const uint16_t U16_ZERO_OFFSET = uint16_t(1<<15);
const uint8_t   U8_ZERO_OFFSET =  uint8_t(1<<7);

const uint32_t S32_FULL_SCALE = uint32_t(1<<31);
const uint16_t S16_FULL_SCALE = uint16_t(1<<15);
const uint8_t   S8_FULL_SCALE =  uint8_t(1<<7);
  
/*!
 * Conversion Primitives for converting real values between Soapy formats.
 * \param from the value to convert from
 * \return the converted value
 */

// saturating conversion: scaled floating point -> integer

/*!
 * Convert a scaled floating point value to an integer type.
 * Values outside the integer type's range saturate at its limits
 * instead of wrapping, so a full-scale input of +1.0 maps to the
 * maximum value rather than overflowing to the minimum.
 * NaN converts to 0. In-range values truncate toward zero.
 * The selects below compile to branch-free min/max so loops vectorize.
 * \tparam IntType the integer type to convert to
 * \tparam FloatType float or double; must represent IntType's limits exactly
 * \param from the value already scaled to the integer's range
 * \return the converted value
 */
template <typename IntType, typename FloatType>
inline IntType saturate(const FloatType from){
  static_assert(std::numeric_limits<FloatType>::digits >= std::numeric_limits<IntType>::digits,
    "FloatType cannot represent the limits of IntType exactly; use double");
  // parenthesized to stay immune to min/max macros from windows.h
  const FloatType lowest = FloatType((std::numeric_limits<IntType>::lowest)());
  const FloatType highest = FloatType((std::numeric_limits<IntType>::max)());
  FloatType x = (from == from) ? from : FloatType(0);
  x = (x < lowest) ? lowest : x;
  x = (x > highest) ? highest : x;
  return IntType(x);
}

// type conversion: float <> signed integers

inline int32_t F32toS32(float from){
  return saturate<int32_t>(double(from) * S32_FULL_SCALE);
}
inline float S32toF32(int32_t from){
  return float(from) / S32_FULL_SCALE;
}

inline int16_t F32toS16(float from){
  return saturate<int16_t>(from * float(S16_FULL_SCALE));
}
inline float S16toF32(int16_t from){
  return float(from) / S16_FULL_SCALE;
}

inline int8_t F32toS8(float from){
  return saturate<int8_t>(from * float(S8_FULL_SCALE));
}
inline float S8toF32(int8_t from){
  return float(from) / S8_FULL_SCALE;
}


// type conversion: offset binary <> two's complement (signed) integers

inline int32_t U32toS32(uint32_t from){
  return int32_t(from - U32_ZERO_OFFSET);
}

inline uint32_t S32toU32(int32_t from){
  return uint32_t(from) + U32_ZERO_OFFSET;
}

inline int16_t U16toS16(uint16_t from){
  return int16_t(from - U16_ZERO_OFFSET);
}

inline uint16_t S16toU16(int16_t from){
  return uint16_t(from) + U16_ZERO_OFFSET;
}

inline int8_t U8toS8(uint8_t from){
  return int8_t(from - U8_ZERO_OFFSET);
}

inline uint8_t S8toU8(int8_t from){
  return uint8_t(from) + U8_ZERO_OFFSET;
}

// size conversion: signed <> signed

inline int16_t S32toS16(int32_t from){
  return int16_t(from >> 16);
}
inline int32_t S16toS32(int16_t from){
  return int32_t(from) * (1 << 16);
}

inline int8_t S16toS8(int16_t from){
  return int8_t(from >> 8);
}
inline int16_t S8toS16(int8_t from){
  return int16_t(from * (1 << 8));
}

// compound conversions

// float <> unsigned (type and size)

inline uint32_t F32toU32(float from){
  return S32toU32(F32toS32(from));
}
inline float U32toF32(uint32_t from){
  return S32toF32(U32toS32(from));
}

inline uint16_t F32toU16(float from){
  return S16toU16(F32toS16(from));
}
inline float U16toF32(uint16_t from){
  return S16toF32(U16toS16(from));
}

inline uint8_t F32toU8(float from){
  return S8toU8(F32toS8(from));
}
inline float U8toF32(uint8_t from){
  return S8toF32(U8toS8(from));
}

// signed <> unsigned (type and size)

inline uint16_t S32toU16(int32_t from){
  return S16toU16(S32toS16(from));
}
inline int32_t U16toS32(uint16_t from){
  return S16toS32(U16toS16(from));
}

inline uint8_t S32toU8(int32_t from){
  return S8toU8(S16toS8(S32toS16(from)));
}
inline int32_t U8toS32(uint8_t from){
  return S16toS32(S8toS16(U8toS8(from)));
}

inline uint8_t S16toU8(int16_t from){
  return S8toU8(S16toS8(from));
}
inline int16_t U8toS16(uint8_t from){
  return S8toS16(U8toS8(from));
}

inline uint16_t S8toU16(int8_t from){
  return S16toU16(S8toS16(from));
}
inline int8_t U16toS8(uint16_t from){
  return S16toS8(U16toS16(from));
}


}
