#ifndef MOZZARELLA_ICO_H
#define MOZZARELLA_ICO_H

/**
 * @file ico.h
 * @brief ICO and CUR directory listing.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief List ICO or CUR directory entries in file order.
 *
 * @details Validates the directory and every entry payload range. Pass @p
 * entries null to query the entry count without writing an array. When
 * @p entries is non-null, @p capacity must be at least the directory entry
 * count. On failure @p entry_count is zeroed and @p err receives a short
 * static ASCII message when non-null.
 *
 * @param bytes The encoded ICO or CUR bytes.
 * @param size The size of @p bytes in bytes.
 * @param entries Optional output array, or null to query the count.
 * @param capacity Capacity of @p entries in entries.
 * @param entry_count Receives the directory entry count.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or undersized input.
 */
b32 mozzarella_ico_list(const u8 *bytes, u64 size,
                        mozzarella_ico_entry_t *entries, u32 capacity,
                        u32 *entry_count, string *err);

//
//
//

/**
 * @brief Decode one ICO or CUR directory entry by index.
 *
 * @details Validates the complete directory, then decodes the entry at
 * @p index in file order. On failure @p out is zeroed.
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
b32 mozzarella_ico_decode_index(arena_t *arena, const u8 *bytes, u64 size,
                                u32 index, mozzarella_image_t *out,
                                string *err);

//
//
//

/**
 * @brief Decode the first ICO or CUR entry matching exact dimensions.
 *
 * @details Validates the complete directory, then decodes the first entry in
 * file order whose width and height equal @p width and @p height. Duplicate
 * dimensions resolve to the earliest entry. On failure @p out is zeroed.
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
b32 mozzarella_ico_decode_size(arena_t *arena, const u8 *bytes, u64 size,
                               u32 width, u32 height, mozzarella_image_t *out,
                               string *err);

#endif // !MOZZARELLA_ICO_H
