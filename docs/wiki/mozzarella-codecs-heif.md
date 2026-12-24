# include/mozzarella/codecs/heif.h File Reference

libheif HEIF image decoder.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_codec_heif_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode a HEIF still image into straight RGBA8 pixels.

- b32 mozzarella_codec_heif_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe a HEIF header for metadata.

## Detailed Description

libheif HEIF image decoder.

## Function Documentation

### mozzarella_codec_heif_decode()

`b32 mozzarella_codec_heif_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode a HEIF still image into straight RGBA8 pixels.

Decodes the primary HEIF image with libheif, converts it to non-premultiplied RGBA8, and applies an embedded RGB ICC profile when present. Animated or sequence HEIF images are not supported.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded HEIF bytes.                                   |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_heif_probe()

`b32 mozzarella_codec_heif_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe a HEIF header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

