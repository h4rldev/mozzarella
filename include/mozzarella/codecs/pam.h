#ifndef MOZZARELLA_CODECS_PAM_H
#define MOZZARELLA_CODECS_PAM_H

/**
 * @file codecs/pam.h
 * @brief Netpbm PAM (P7) image decoder.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Decode a PAM image into RGBA8 pixels.
 *
 * @details Supports binary P7 rasters with DEPTH 1 through 4 and MAXVAL 1
 * through 65535. Without TUPLTYPE, depth maps to grayscale, grayscale-alpha,
 * RGB, or RGBA. Offered visual TUPLTYPE values are validated against DEPTH
 * and MAXVAL. Header comments and blank lines are accepted.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded PAM bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_pam_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Probe a PAM header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_pam_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err);

#endif // !MOZZARELLA_CODECS_PAM_H
