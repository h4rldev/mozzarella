# include/mozzarella/codecs/svg.h File Reference

resvg-backed SVG decoder.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_codec_svg_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode a vector-only SVG image into RGBA8 pixels.

- b32 mozzarella_codec_svg_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe an SVG header for metadata.

## Detailed Description

resvg-backed SVG decoder.

## Function Documentation

### mozzarella_codec_svg_decode()

`b32 mozzarella_codec_svg_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode a vector-only SVG image into RGBA8 pixels.

Renders at the intrinsic viewport. Text, embedded raster images, external resources, and CSS imports are rejected; scripts are ignored.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded SVG bytes.                                    |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, unsupported, or oversized input.

### mozzarella_codec_svg_probe()

`b32 mozzarella_codec_svg_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe an SVG header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

