#ifndef MOZZARELLA_PROBE_H
#define MOZZARELLA_PROBE_H

/**
 * @file probe.h
 * @brief Header-only image metadata probing.
 */

/***********************************/

#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Probe encoded image metadata without decoding pixels.
 *
 * @details Uses the same sniff path as @ref mozzarella_decode and parses only
 * header or animation metadata. No pixel buffer is allocated. Static formats
 * report `frame_count` 1 and `loop_count` 1; animated GIF, APNG, and WebP
 * report their real counts. GIF loops follow the total-play convention.
 * `orientation` is an EXIF-style value from 1 through 8, or 0 when missing or
 * malformed. On failure @p out is zeroed and @p err receives a short static
 * ASCII message when non-null.
 *
 * @param bytes The encoded image bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the probed metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or oversized input.
 */
b32 mozzarella_probe(const u8 *bytes, u64 size, mozzarella_metadata_t *out,
                     string *err);

//
//
//

/**
 * @brief Parse an EXIF-style orientation from a metadata payload.
 *
 * @details Accepts raw TIFF headers, an `Exif\0\0` prefix, and container
 * prefixes carrying a 4-byte TIFF header offset such as HEIF Exif items.
 * Malformed data or an orientation outside 1 through 8 returns 0.
 *
 * @param bytes The metadata payload.
 * @param size The size of @p bytes in bytes.
 *
 * @return EXIF orientation 1 through 8, or 0 when absent or malformed.
 */
u8 mozzarella_probe_exif_orientation(const u8 *bytes, u64 size);

#endif // !MOZZARELLA_PROBE_H
