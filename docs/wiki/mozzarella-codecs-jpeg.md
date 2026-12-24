# include/mozzarella/codecs/jpeg.h File Reference

libjpeg-turbo image decoder.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_codec_jpeg_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode a JPEG image into RGBA8 pixels.

- b32 mozzarella_codec_jpeg_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe a JPEG header for metadata.

## Detailed Description

libjpeg-turbo image decoder.

## Function Documentation

### mozzarella_codec_jpeg_decode()

`b32 mozzarella_codec_jpeg_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode a JPEG image into RGBA8 pixels.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded JPEG bytes.                                   |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_jpeg_probe()

`b32 mozzarella_codec_jpeg_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe a JPEG header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

