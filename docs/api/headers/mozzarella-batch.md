# include/mozzarella/batch.h File Reference

Internal animation frame batching driver.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Data Structures

- struct mozzarella_frame_batch

  Batch accumulator and callback state.

## Typedefs

- typedef struct mozzarella_frame_batch mozzarella_frame_batch_t

  Batch accumulator and callback state.

## Functions

- b32 mozzarella_frame_batch_init (arena_t \*arena, const mozzarella_animation_info_t \*info, u32 batch_size, mozzarella_batch_fn on_batch, void \*context, mozzarella_frame_batch_t \*out, string \*err)

  Initialize batch storage and validate the batch pixel budget.

- b32 mozzarella_frame_batch_push (mozzarella_frame_batch_t \*batch, const u8 \*pixels, u32 delay_num, u32 delay_den, string \*err)

  Copy one composited frame into the current batch.

- b32 mozzarella_frame_batch_finish (mozzarella_frame_batch_t \*batch, string \*err)

  Verify all frames were pushed and flush the final partial batch.

## Detailed Description

Internal animation frame batching driver.

## Typedef Documentation

### mozzarella_frame_batch_t

`typedef struct mozzarella_frame_batch mozzarella_frame_batch_t`

Batch accumulator and callback state.

## Function Documentation

### mozzarella_frame_batch_finish()

`b32 mozzarella_frame_batch_finish (mozzarella_frame_batch_t * batch, string * err)`

Verify all frames were pushed and flush the final partial batch.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| batch | The initialized batch state.    |
| err   | Optional error string, or null. |

**Returns**

True on success, false on count mismatch or callback abort.

### mozzarella_frame_batch_init()

`b32 mozzarella_frame_batch_init (arena_t * arena, const mozzarella_animation_info_t * info, u32 batch_size, mozzarella_batch_fn on_batch, void * context, mozzarella_frame_batch_t * out, string * err)`

Initialize batch storage and validate the batch pixel budget.

Rejects zero dimensions, a zero frame count, a null callback, `batch_size` outside 1 to MOZZARELLA_MAX_BATCH_FRAMES, and `width * height * batch_size` over MOZZARELLA_MAX_PIXELS.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena owning batch storage. |
| info | The animation metadata shared with every callback. |
| batch_size | Frames per callback, 1 to MOZZARELLA_MAX_BATCH_FRAMES. |
| on_batch | The callback to invoke per batch. |
| context | Caller context passed to `on_batch`. |
| out | Receives the initialized batch state, or a zeroed value on error. |
| err | Optional error string, or null. |

**Returns**

True on success, false on invalid arguments or over-cap pixels.

### mozzarella_frame_batch_push()

`b32 mozzarella_frame_batch_push (mozzarella_frame_batch_t * batch, const u8 * pixels, u32 delay_num, u32 delay_den, string * err)`

Copy one composited frame into the current batch.

Calls mozzarella_batch_fn when the batch fills. A callback false return aborts and propagates its error, or sets a generic abort error when the callback left `err` unchanged.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| batch     | The initialized batch state.               |
| pixels    | Borrowed full-canvas RGBA8 pixels to copy. |
| delay_num | The frame delay numerator.                 |
| delay_den | The frame delay denominator, nonzero.      |
| err       | Optional error string, or null.            |

**Returns**

True on success, false on invalid input, overflow, or abort.

