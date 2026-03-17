/**
 * @file Platform_Types.h
 * @brief Platform-independent primitive type definitions.
 *
 * Provides fixed-width integer and boolean types for use across all
 * layers of the communication stack demo. Based on AUTOSAR Platform_Types
 * conventions, implemented via stdint.h and stdbool.h.
 */

#ifndef PLATFORM_TYPES_H
#define PLATFORM_TYPES_H

#include <stdint.h>
#include <stdbool.h>

/** @brief Unsigned 8-bit integer type. */
typedef uint8_t  uint8;

/** @brief Unsigned 16-bit integer type. */
typedef uint16_t uint16;

/** @brief Unsigned 32-bit integer type. */
typedef uint32_t uint32;

/** @brief Signed 8-bit integer type. */
typedef int8_t   sint8;

/** @brief Signed 16-bit integer type. */
typedef int16_t  sint16;

/** @brief Signed 32-bit integer type. */
typedef int32_t  sint32;

/** @brief Boolean type (maps to C99 _Bool via stdbool.h). */
typedef bool     boolean;

/** @brief Boolean true value. */
#ifndef TRUE
#define TRUE  (1u)
#endif

/** @brief Boolean false value. */
#ifndef FALSE
#define FALSE (0u)
#endif

#endif /* PLATFORM_TYPES_H */
