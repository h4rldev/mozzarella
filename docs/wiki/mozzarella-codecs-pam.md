# include/mozzarella/codecs/pam.h File Reference

Netpbm PAM (P7) image decoder.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_codec_pam_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode a PAM image into RGBA8 pixels.

- b32 mozzarella_codec_pam_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe a PAM header for metadata.

## Detailed Description

Netpbm PAM (P7) image decoder.

## Function Documentation

### mozzarella_codec_pam_decode()

`b32 mozzarella_codec_pam_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode a PAM image into RGBA8 pixels.

Supports binary P7 rasters with DEPTH 1 through 4 and MAXVAL 1 through 65535. Without TUPLTYPE, depth maps to grayscale, grayscale-alpha, RGB, or RGBA. Offered visual TUPLTYPE values are validated against DEPTH and MAXVAL. Header comments and blank lines are accepted.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded PAM bytes.                                    |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_pam_probe()

`b32 mozzarella_codec_pam_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe a PAM header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

