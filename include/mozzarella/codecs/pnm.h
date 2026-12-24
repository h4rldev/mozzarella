#ifndef MOZZARELLA_CODECS_PNM_H
#define MOZZARELLA_CODECS_PNM_H

/**
 * @file codecs/pnm.h
 * @brief Netpbm PNM (PBM, PGM, PPM) image decoder.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Decode a PNM image into RGBA8 pixels.
 *
 * @details Supports P1 through P6: ASCII and binary PBM, PGM, and PPM.
 * PAM (P7) is not supported.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded PNM bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_codec_pnm_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Probe a PNM header for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_pnm_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err);

#endif // !MOZZARELLA_CODECS_PNM_H
