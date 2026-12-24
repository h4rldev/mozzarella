# include/mozzarella/codecs/tiff.h File Reference

libtiff baseline image decoder.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_codec_tiff_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode a TIFF image into straight RGBA8 pixels.

- b32 mozzarella_codec_tiff_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe a TIFF header for metadata.

## Detailed Description

libtiff baseline image decoder.

## Function Documentation

### mozzarella_codec_tiff_decode()

`b32 mozzarella_codec_tiff_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode a TIFF image into straight RGBA8 pixels.

Supports classic little- or big-endian TIFF strips with 1-, 2-, 4-, or 8-bit grayscale, 8-bit palette, RGB, and RGBA samples. Tiled and unsupported variants fail cleanly.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded TIFF bytes.                                   |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_tiff_probe()

`b32 mozzarella_codec_tiff_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe a TIFF header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

