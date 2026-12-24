# include/mozzarella/codecs/ico.h File Reference

ICO and CUR image decoder.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_codec_ico_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode an ICO or CUR image into RGBA8 pixels.

- b32 mozzarella_codec_ico_decode_index (arena_t \*arena, const u8 \*bytes, u64 size, u32 index, mozzarella_image_t \*out, string \*err)

  Decode an ICO or CUR directory entry by index.

- b32 mozzarella_codec_ico_decode_size (arena_t \*arena, const u8 \*bytes, u64 size, u32 width, u32 height, mozzarella_image_t \*out, string \*err)

  Decode the first ICO or CUR entry with exact dimensions.

- b32 mozzarella_codec_ico_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe an ICO or CUR directory for metadata.

- b32 mozzarella_codec_ico_list (const u8 \*bytes, u64 size, mozzarella_ico_entry_t \*entries, u32 capacity, u32 \*entry_count, string \*err)

  List ICO or CUR directory entries.

## Detailed Description

ICO and CUR image decoder.

## Function Documentation

### mozzarella_codec_ico_decode()

`b32 mozzarella_codec_ico_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode an ICO or CUR image into RGBA8 pixels.

Selects the largest directory entry and decodes its PNG or BMP payload.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded ICO or CUR bytes.                             |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, unsupported, or oversized input.

### mozzarella_codec_ico_decode_index()

`b32 mozzarella_codec_ico_decode_index (arena_t * arena, const u8 * bytes, u64 size, u32 index, mozzarella_image_t * out, string * err)`

Decode an ICO or CUR directory entry by index.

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

### mozzarella_codec_ico_decode_size()

`b32 mozzarella_codec_ico_decode_size (arena_t * arena, const u8 * bytes, u64 size, u32 width, u32 height, mozzarella_image_t * out, string * err)`

Decode the first ICO or CUR entry with exact dimensions.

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

### mozzarella_codec_ico_list()

`b32 mozzarella_codec_ico_list (const u8 * bytes, u64 size, mozzarella_ico_entry_t * entries, u32 capacity, u32 * entry_count, string * err)`

List ICO or CUR directory entries.

Internal directory listing used by mozzarella_ico_list.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes       | The encoded bytes.                                 |
| size        | The size of `bytes` in bytes.                      |
| entries     | Optional output array, or null to query the count. |
| capacity    | Capacity of `entries` in entries.                  |
| entry_count | Receives the directory entry count.                |
| err         | Optional error string, or null.                    |

**Returns**

True on success, false on invalid or truncated input.

### mozzarella_codec_ico_probe()

`b32 mozzarella_codec_ico_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe an ICO or CUR directory for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

