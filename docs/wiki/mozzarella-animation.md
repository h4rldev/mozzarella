# include/mozzarella/animation.h File Reference

Decode one animation cycle in caller-sized batches.

    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_decode_animation (const u8 \*bytes, u64 size, u32 batch_size, mozzarella_batch_fn on_batch, void \*context, string \*err)

  Decode one complete animation cycle.

## Detailed Description

Decode one animation cycle in caller-sized batches.

## Function Documentation

### mozzarella_decode_animation()

`b32 mozzarella_decode_animation (const u8 * bytes, u64 size, u32 batch_size, mozzarella_batch_fn on_batch, void * context, string * err)`

Decode one complete animation cycle.

Sniffs `bytes` and delivers every frame in one cycle, composited onto full-canvas RGBA8 images matching the static pixel contract. Frames arrive in order in batches of exactly `batch_size` frames except the final batch. Static formats produce a one-frame cycle with `loop_count` 1 and delay 0/1. SVG animations are not evaluated; an SVG yields its static image. One call never repeats the cycle; the caller applies the `loop_count` policy.

Frame delay is `delay_num / delay_den` seconds with a nonzero denominator. `loop_count` is total cycles, 0 meaning infinite. Frame pixels are borrowed and valid only during the callback. On failure, decoding stops; any error already set by the callback is preserved.

Rejects null bytes, empty input, a null callback, zero `batch_size`, `batch_size` over MOZZARELLA_MAX_BATCH_FRAMES, and inputs whose `width * height * batch_size` exceeds MOZZARELLA_MAX_PIXELS.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes      | The encoded image bytes.                                     |
| size       | The size of `bytes` in bytes.                                |
| batch_size | Frames per callback batch, 1 to MOZZARELLA_MAX_BATCH_FRAMES. |
| on_batch   | Batch callback, called at least once on success.             |
| context    | Caller context passed to `on_batch`.                         |
| err        | Optional error string, or null.                              |

**Returns**

True when every frame was delivered, false on invalid input, unsupported format, abort, or callback failure.

