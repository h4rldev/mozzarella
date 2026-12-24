# include/mozzarella/codecs/avif.h File Reference

libavif AVIF image decoder.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_codec_avif_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode an AVIF still image into straight RGBA8 pixels.

- b32 mozzarella_codec_avif_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe an AVIF header for metadata.

## Detailed Description

libavif AVIF image decoder.

## Function Documentation

### mozzarella_codec_avif_decode()

`b32 mozzarella_codec_avif_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode an AVIF still image into straight RGBA8 pixels.

Decodes the primary AVIF image with libavif, converts it to non-premultiplied RGBA8, and applies an embedded RGB ICC profile when present. Animated AVIF sequences are not supported.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded AVIF bytes.                                   |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_avif_probe()

`b32 mozzarella_codec_avif_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe an AVIF header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

