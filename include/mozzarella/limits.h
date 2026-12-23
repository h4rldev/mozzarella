#ifndef MOZZARELLA_LIMITS_H
#define MOZZARELLA_LIMITS_H

/**
 * @file limits.h
 * @brief Shared decode validation and pixel allocation.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/** Maximum decoded pixel count, as a fixed trust-boundary limit. */
#define MOZZARELLA_MAX_PIXELS 64000000u

//
//
//

/**
 * @brief Validate dimensions and allocate the destination pixel buffer.
 *
 * @details Rejects null arguments, zero dimensions, and dimensions over
 * @ref MOZZARELLA_MAX_PIXELS. On success, fills @p out with an arena-owned
 * buffer of exactly `width * height * 4` bytes. On failure, zeroes @p out and
 * fills @p err when non-null.
 *
 * @pre @p out must be valid and cannot be null.
 *
 * @param arena The arena that owns the pixel buffer.
 * @param width The image width in pixels.
 * @param height The image height in pixels.
 * @param out Receives the prepared image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on validation failure.
 */
b32 mozzarella_image_prepare(arena_t *arena, u32 width, u32 height,
                             mozzarella_image_t *out, string *err);

#endif // !MOZZARELLA_LIMITS_H
