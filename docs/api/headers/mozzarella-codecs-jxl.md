# include/mozzarella/codecs/jxl.h File Reference

libjxl JPEG XL image decoder.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_codec_jxl_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode a JPEG XL still image into straight RGBA8 pixels.

- b32 mozzarella_codec_jxl_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe a JPEG XL header for metadata.

## Detailed Description

libjxl JPEG XL image decoder.

## Function Documentation

### mozzarella_codec_jxl_decode()

`b32 mozzarella_codec_jxl_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode a JPEG XL still image into straight RGBA8 pixels.

Decodes the image with libjxl in codestream or container form, converts it to non-premultiplied RGBA8 without applying orientation, and applies the decoder output ICC profile when present. Animated JPEG XL images are not supported.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded JPEG XL bytes.                                |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_jxl_probe()

`b32 mozzarella_codec_jxl_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe a JPEG XL header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid, truncated, or oversized input.

