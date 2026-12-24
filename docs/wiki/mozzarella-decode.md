# include/mozzarella/decode.h File Reference

Image decoding entry points.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode encoded image bytes into an RGBA8 image.

- const cstr \* mozzarella_codec_name (const u8 \*bytes, u64 size)

  Return the sniffed format name for some bytes.

## Detailed Description

Image decoding entry points.

## Function Documentation

### mozzarella_codec_name()

`const cstr * mozzarella_codec_name (const u8 * bytes, u64 size)`

Return the sniffed format name for some bytes.

Uses the same sniff path as mozzarella_decode. Returns one of the static format names, such as `"png"`, `"jpeg"`, or `"tga"`, or null when nothing matches.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded image bytes.      |
| size  | The size of `bytes` in bytes. |

**Returns**

The static format name, or null.

### mozzarella_decode()

`b32 mozzarella_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode encoded image bytes into an RGBA8 image.

The format is sniffed from the bytes. On failure `out` is zeroed and `err` receives a short static ASCII message when non-null. The pixel buffer is allocated from the caller's arena; temporary decode storage is released before return.

**Precondition**

`out` must be valid and cannot be null.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded image bytes.                                  |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on unsupported, invalid, or truncated input.

