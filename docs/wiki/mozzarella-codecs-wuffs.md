# include/mozzarella/codecs/wuffs.h File Reference

Wuffs-backed image decoders.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_codec_png_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode a PNG image into RGBA8 pixels.

- b32 mozzarella_codec_png_animate (arena_t \*arena, const u8 \*bytes, u64 size, u32 batch_size, mozzarella_batch_fn on_batch, void \*context, string \*err)

  Decode one complete APNG animation cycle into batched RGBA8 frames.

- b32 mozzarella_codec_gif_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode the first frame of a GIF image into RGBA8 pixels.

- b32 mozzarella_codec_gif_animate (arena_t \*arena, const u8 \*bytes, u64 size, u32 batch_size, mozzarella_batch_fn on_batch, void \*context, string \*err)

  Decode one complete GIF animation cycle into batched RGBA8 frames.

- b32 mozzarella_codec_bmp_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode a BMP image into RGBA8 pixels.

- b32 mozzarella_codec_wbmp_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode a WBMP image into RGBA8 pixels.

- b32 mozzarella_codec_nie_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode a NIE image into RGBA8 pixels.

- b32 mozzarella_codec_tga_decode (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode a TGA image into RGBA8 pixels.

- b32 mozzarella_codec_png_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe a PNG or APNG header for metadata.

- b32 mozzarella_codec_gif_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe a GIF header for metadata.

- b32 mozzarella_codec_bmp_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe a BMP header for metadata.

- b32 mozzarella_codec_wbmp_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe a WBMP header for metadata.

- b32 mozzarella_codec_nie_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe a NIE header for metadata.

- b32 mozzarella_codec_tga_probe (const u8 \*bytes, u64 size, mozzarella_metadata_t \*out, string \*err)

  Probe a TGA header for metadata.

## Detailed Description

Wuffs-backed image decoders.

## Function Documentation

### mozzarella_codec_bmp_decode()

`b32 mozzarella_codec_bmp_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode a BMP image into RGBA8 pixels.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded BMP bytes.                                    |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_bmp_probe()

`b32 mozzarella_codec_bmp_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe a BMP header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

### mozzarella_codec_gif_animate()

`b32 mozzarella_codec_gif_animate (arena_t * arena, const u8 * bytes, u64 size, u32 batch_size, mozzarella_batch_fn on_batch, void * context, string * err)`

Decode one complete GIF animation cycle into batched RGBA8 frames.

Every emitted frame is a composited full-canvas RGBA8 image. Frame pixels are copied into batch storage owned by `arena` and are only valid for the duration of the callback.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena      | The arena owning temporary decode and batch storage.   |
| bytes      | The encoded GIF bytes.                                 |
| size       | The size of `bytes` in bytes.                          |
| batch_size | Frames per callback, 1 to MOZZARELLA_MAX_BATCH_FRAMES. |
| on_batch   | Callback receiving each batch.                         |
| context    | Caller context passed to `on_batch`.                   |
| err        | Optional error string, or null.                        |

**Returns**

True on success, false on invalid input, limits, or callback abort.

### mozzarella_codec_gif_decode()

`b32 mozzarella_codec_gif_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode the first frame of a GIF image into RGBA8 pixels.

Decodes only the first frame. Transparent pixels are written as zero-valued RGBA bytes.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded GIF bytes.                                    |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_gif_probe()

`b32 mozzarella_codec_gif_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe a GIF header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

### mozzarella_codec_nie_decode()

`b32 mozzarella_codec_nie_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode a NIE image into RGBA8 pixels.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded NIE bytes.                                    |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_nie_probe()

`b32 mozzarella_codec_nie_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe a NIE header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

### mozzarella_codec_png_animate()

`b32 mozzarella_codec_png_animate (arena_t * arena, const u8 * bytes, u64 size, u32 batch_size, mozzarella_batch_fn on_batch, void * context, string * err)`

Decode one complete APNG animation cycle into batched RGBA8 frames.

Every emitted frame is a composited full-canvas RGBA8 image. Frame pixels are copied into batch storage owned by `arena` and are only valid for the duration of the callback. Static PNGs yield one frame.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena      | The arena owning temporary decode and batch storage.   |
| bytes      | The encoded PNG or APNG bytes.                         |
| size       | The size of `bytes` in bytes.                          |
| batch_size | Frames per callback, 1 to MOZZARELLA_MAX_BATCH_FRAMES. |
| on_batch   | Callback receiving each batch.                         |
| context    | Caller context passed to `on_batch`.                   |
| err        | Optional error string, or null.                        |

**Returns**

True on success, false on invalid input, limits, or callback abort.

### mozzarella_codec_png_decode()

`b32 mozzarella_codec_png_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode a PNG image into RGBA8 pixels.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded PNG bytes.                                    |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_png_probe()

`b32 mozzarella_codec_png_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe a PNG or APNG header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

### mozzarella_codec_tga_decode()

`b32 mozzarella_codec_tga_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode a TGA image into RGBA8 pixels.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded TGA bytes.                                    |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_tga_probe()

`b32 mozzarella_codec_tga_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe a TGA header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

### mozzarella_codec_wbmp_decode()

`b32 mozzarella_codec_wbmp_decode (arena_t * arena, const u8 * bytes, u64 size, mozzarella_image_t * out, string * err)`

Decode a WBMP image into RGBA8 pixels.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded WBMP bytes.                                   |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid, truncated, or oversized input.

### mozzarella_codec_wbmp_probe()

`b32 mozzarella_codec_wbmp_probe (const u8 * bytes, u64 size, mozzarella_metadata_t * out, string * err)`

Probe a WBMP header for metadata.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded bytes.                               |
| size  | The size of `bytes` in bytes.                    |
| out   | Receives metadata, or a zeroed value on failure. |
| err   | Optional error string, or null.                  |

**Returns**

True on success, false on invalid or truncated input.

