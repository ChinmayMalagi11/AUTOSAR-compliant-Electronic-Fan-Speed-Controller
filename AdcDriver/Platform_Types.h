
/*******************************************************************************
 * File:        Platform_Types.h
 * Module:      Platform Types
 * Description: Platform-specific data type definitions
 * MCU:         Infineon AURIX TC397
 * Compiler:    TASKING TriCore
 * Standard:    AUTOSAR Classic Platform
 ******************************************************************************/

#ifndef PLATFORM_TYPES_H
#define PLATFORM_TYPES_H

#include <stdint.h>

#define CPU_TYPE_8       8U
#define CPU_TYPE_16      16U
#define CPU_TYPE_32      32U
#define CPU_TYPE_64      64U

/* AURIX TC397 TriCore CPU is 32-bit */
#define CPU_TYPE         CPU_TYPE_32

#define MSB_FIRST        0U
#define LSB_FIRST        1U
#define CPU_BIT_ORDER    LSB_FIRST

#define HIGH_BYTE_FIRST  0U
#define LOW_BYTE_FIRST   1U
/* AURIX TC397 uses little-endian byte ordering */
#define CPU_BYTE_ORDER   LOW_BYTE_FIRST

typedef uint8_t  uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;

typedef int8_t   sint8;
typedef int16_t  sint16;
typedef int32_t  sint32;
typedef int64_t  sint64;

typedef float  float32;
typedef double float64;

typedef uint8 boolean;

#endif /* PLATFORM_TYPES_H */
