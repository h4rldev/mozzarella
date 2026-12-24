# include/mozzarella/codecs/webp.h File Reference

libwebp image decoder.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_codec_webp_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode a WebP image into RGBA8 pixels.

- b32 mozzarella_codec_webp_animate (arena_t \*arena, const u8 \*bytes, u64 size, u32 batch_size, mozzarella_batch_fn on_batch, void \*context, string \*err)

  Decode one complete animated WebP cycle into batched RGBA8 frames.

- b32 mozzarella_codec_webp_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe a WebP header for metadata.

## Detailed Description

libwebp image decoder.

## Function Documentation

### mozzarella_codec_webp_animate()

`b32 mozzarella_codec_webp_animate (arena_t * arena, const u8 * bytes, u64 size, u32 batch_size, mozzarella_batch_fn on_batch, void * context, string * err)`

Decode one complete animated WebP cycle into batched RGBA8 frames.

Every emitted frame is a composited full-canvas RGBA8 image. Frame pixels are copied into batch storage owned by `arena` and are only valid for the duration of the callback. Static WebPs yield one frame.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena      | The arena owning temporary decode and batch storage.   |
| bytes      | The encoded WebP bytes.                                |
| size       | The size of `bytes` in bytes.                          |
| batch_size | Frames per callback, 1 to MOZZARELLA_MAX_BATCH_FRAMES. |
| on_batch   | Callback receiving each batch.                         |
| context    | Caller context passed to `on_batch`.                   |
| err        | Optional error string, or null.                        |

**Returns**

True on success, false on invalid input, limits, or callback abort.

### mozzarella_codec_webp_decode()

`b32 mozzarella_codec_webp_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode a WebP image into RGBA8 pixels.

Decodes only the first frame of an animated WebP.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded WebP bytes.                                   |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_webp_probe()

`b32 mozzarella_codec_webp_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe a WebP header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

