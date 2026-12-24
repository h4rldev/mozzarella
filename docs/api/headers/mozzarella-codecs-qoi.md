# include/mozzarella/codecs/qoi.h File Reference

Quite OK Image decoder.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_codec_qoi_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode a QOI image into RGBA8 pixels.

- b32 mozzarella_codec_qoi_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe a QOI header for metadata.

## Detailed Description

Quite OK Image decoder.

## Function Documentation

### mozzarella_codec_qoi_decode()

`b32 mozzarella_codec_qoi_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode a QOI image into RGBA8 pixels.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded QOI bytes.                                    |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_qoi_probe()

`b32 mozzarella_codec_qoi_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe a QOI header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

