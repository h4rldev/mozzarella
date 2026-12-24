# include/mozzarella/probe.h File Reference

Header-only image metadata probing.

    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe encoded image metadata without decoding pixels.

- u8 mozzarella_probe_exif_orientation (const u8 \*bytes, u64 size)

  Parse an EXIF-style orientation from a metadata payload.

## Detailed Description

Header-only image metadata probing.

## Function Documentation

### mozzarella_probe()

`b32 mozzarella_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe encoded image metadata without decoding pixels.

Uses the same sniff path as mozzarella_decode and parses only header or animation metadata. No pixel buffer is allocated. Static formats report `frame_count` 1 and `loop_count` 1; animated GIF, APNG, and WebP report their real counts. GIF loops follow the total-play convention. `orientation` is an EXIF-style value from 1 through 8, or 0 when missing or malformed. On failure `out` is zeroed and `err` receives a short static ASCII message when non-null.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded image bytes.                                    |
| size  | The size of `bytes` in bytes.                               |
| out   | Receives the probed metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                             |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_probe_exif_orientation()

`u8 mozzarella_probe_exif_orientation (const u8 * bytes, u64 size)`

Parse an EXIF-style orientation from a metadata payload.

Accepts raw TIFF headers, an `Exif\0\0` prefix, and container prefixes carrying a 4-byte TIFF header offset such as HEIF Exif items. Malformed data or an orientation outside 1 through 8 returns 0.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The metadata payload.         |
| size  | The size of `bytes` in bytes. |

**Returns**

EXIF orientation 1 through 8, or 0 when absent or malformed.

