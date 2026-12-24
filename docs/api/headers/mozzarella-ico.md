# include/mozzarella/ico.h File Reference

ICO and CUR directory listing.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_ico_list (const u8 \*bytes, u64 size, mozzarella_ico_entry_t \*entries, u32 capacity, u32 \*entry_count, string \*err)

  List ICO or CUR directory entries in file order.

- b32 mozzarella_ico_decode_index (arena_t \*arena, const u8 \*bytes, u64 size, u32 index, mozzarella_image_t \*out, string \*err)

  Decode one ICO or CUR directory entry by index.

- b32 mozzarella_ico_decode_size (arena_t \*arena, const u8 \*bytes, u64 size, u32 width, u32 height, mozzarella_image_t \*out, string \*err)

  Decode the first ICO or CUR entry matching exact dimensions.

## Detailed Description

ICO and CUR directory listing.

## Function Documentation

### mozzarella_ico_decode_index()

`b32 mozzarella_ico_decode_index (arena_t * arena, const u8 * bytes, u64 size, u32 index, mozzarella_image_t * out, string * err)`

Decode one ICO or CUR directory entry by index.

Validates the complete directory, then decodes the entry at `index` in file order. On failure `out` is zeroed.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded ICO or CUR bytes.                             |
| size  | The size of `bytes` in bytes.                             |
| index | Zero-based directory entry index.                         |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, unsupported, or out-of-range input.

### mozzarella_ico_decode_size()

`b32 mozzarella_ico_decode_size (arena_t * arena, const u8 * bytes, u64 size, u32 width, u32 height, mozzarella_image_t * out, string * err)`

Decode the first ICO or CUR entry matching exact dimensions.

Validates the complete directory, then decodes the first entry in file order whose width and height equal `width` and `height`. Duplicate dimensions resolve to the earliest entry. On failure `out` is zeroed.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena  | The arena that owns the returned pixels.                  |
| bytes  | The encoded ICO or CUR bytes.                             |
| size   | The size of `bytes` in bytes.                             |
| width  | Requested width in pixels.                                |
| height | Requested height in pixels.                               |
| out    | Receives the decoded image, or a zeroed value on failure. |
| err    | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, unsupported, missing, or oversized input.

### mozzarella_ico_list()

`b32 mozzarella_ico_list (const u8 * bytes, u64 size, mozzarella_ico_entry_t * entries, u32 capacity, u32 * entry_count, string * err)`

List ICO or CUR directory entries in file order.

Validates the directory and every entry payload range. Pass `entries` null to query the entry count without writing an array. When `entries` is non-null, `capacity` must be at least the directory entry count. On failure `entry_count` is zeroed and `err` receives a short static ASCII message when non-null.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes       | The encoded ICO or CUR bytes.                      |
| size        | The size of `bytes` in bytes.                      |
| entries     | Optional output array, or null to query the count. |
| capacity    | Capacity of `entries` in entries.                  |
| entry_count | Receives the directory entry count.                |
| err         | Optional error string, or null.                    |

**Returns**

True on success, false on invalid, truncated, or undersized input.

