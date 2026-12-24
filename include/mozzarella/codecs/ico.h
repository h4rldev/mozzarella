#ifndef MOZZARELLA_CODECS_ICO_H
#define MOZZARELLA_CODECS_ICO_H

/**
 * @file codecs/ico.h
 * @brief ICO and CUR image decoder.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Decode an ICO or CUR image into RGBA8 pixels.
 *
 * @details Selects the largest directory entry and decodes its PNG or BMP
 * payload.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded ICO or CUR bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, unsupported, or
 * oversized input.
 */
b32 mozzarella_codec_ico_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Decode an ICO or CUR directory entry by index.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded ICO or CUR bytes.
 * @param size The size of @p bytes in bytes.
 * @param index Zero-based directory entry index.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, unsupported, or
 * out-of-range input.
 */
b32 mozzarella_codec_ico_decode_index(arena_t *arena, const u8 *bytes, u64 size,
                                      u32 index, mozzarella_image_t *out,
                                      string *err);

//
//
//

/**
 * @brief Decode the first ICO or CUR entry with exact dimensions.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded ICO or CUR bytes.
 * @param size The size of @p bytes in bytes.
 * @param width Requested width in pixels.
 * @param height Requested height in pixels.
 * @param out Receives the decoded image, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, unsupported, missing,
 * or oversized input.
 */
b32 mozzarella_codec_ico_decode_size(arena_t *arena, const u8 *bytes, u64 size,
                                     u32 width, u32 height,
                                     mozzarella_image_t *out, string *err);

//
//
//

/**
 * @brief Probe an ICO or CUR directory for metadata.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata, or a zeroed value on failure.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_ico_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err);

//
//
//

/**
 * @brief List ICO or CUR directory entries.
 *
 * @details Internal directory listing used by @ref mozzarella_ico_list.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param entries Optional output array, or null to query the count.
 * @param capacity Capacity of @p entries in entries.
 * @param entry_count Receives the directory entry count.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated input.
 */
b32 mozzarella_codec_ico_list(const u8 *bytes, u64 size,
                              mozzarella_ico_entry_t *entries, u32 capacity,
                              u32 *entry_count, string *err);

#endif // !MOZZARELLA_CODECS_ICO_H
