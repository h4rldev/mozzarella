# include/mozzarella/compositor.h File Reference

Internal full-canvas animation compositor.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Data Structures

- struct mozzarella_raw_frame

  One codec-decoded frame rectangle before canvas composition.

- struct mozzarella_compositor

  Reusable full-canvas compositor.

## Typedefs

- typedef enum mozzarella_disposal mozzarella_disposal_t

- typedef enum mozzarella_blend mozzarella_blend_t

- typedef struct mozzarella_raw_frame mozzarella_raw_frame_t

  One codec-decoded frame rectangle before canvas composition.

- typedef struct mozzarella_compositor mozzarella_compositor_t

  Reusable full-canvas compositor.

## Enumerations

- enum mozzarella_disposal { MOZZARELLA_DISPOSAL_NONE = 0 , MOZZARELLA_DISPOSAL_BACKGROUND = 1 , MOZZARELLA_DISPOSAL_PREVIOUS = 2 }

- enum mozzarella_blend { MOZZARELLA_BLEND_SOURCE = 0 , MOZZARELLA_BLEND_OVER = 1 }

## Functions

- b32 mozzarella_compositor_init (arena_t \*arena, u32 width, u32 height, mozzarella_compositor_t \*out, string \*err)

  Initialize a transparent full-canvas compositor.

- b32 mozzarella_compositor_draw (mozzarella_compositor_t \*comp, const mozzarella_raw_frame_t \*frame, const u8 \*\*out_pixels, string \*err)

  Composite one raw frame and return the current full canvas.

## Detailed Description

Internal full-canvas animation compositor.

## Typedef Documentation

### mozzarella_blend_t

`typedef enum mozzarella_blend mozzarella_blend_t`

How a raw frame rect combines with the destination canvas.

### mozzarella_compositor_t

`typedef struct mozzarella_compositor mozzarella_compositor_t`

Reusable full-canvas compositor.

### mozzarella_disposal_t

`typedef enum mozzarella_disposal mozzarella_disposal_t`

How a frame rect is treated before the next frame is drawn.

### mozzarella_raw_frame_t

`typedef struct mozzarella_raw_frame mozzarella_raw_frame_t`

One codec-decoded frame rectangle before canvas composition.

## Enumeration Type Documentation

### mozzarella_blend

`enum mozzarella_blend`

How a raw frame rect combines with the destination canvas.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| MOZZARELLA_BLEND_SOURCE |     |
| MOZZARELLA_BLEND_OVER   |     |

### mozzarella_disposal

`enum mozzarella_disposal`

How a frame rect is treated before the next frame is drawn.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| MOZZARELLA_DISPOSAL_NONE       |     |
| MOZZARELLA_DISPOSAL_BACKGROUND |     |
| MOZZARELLA_DISPOSAL_PREVIOUS   |     |

## Function Documentation

### mozzarella_compositor_draw()

`b32 mozzarella_compositor_draw (mozzarella_compositor_t * comp, const mozzarella_raw_frame_t * frame, const u8 ** out_pixels, string * err)`

Composite one raw frame and return the current full canvas.

Applies the previous frame's pending disposal first. Snapshots the canvas before drawing when this frame requests previous disposal. Background disposal clears the frame rect to transparent black.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| comp       | The initialized compositor.                     |
| frame      | The raw frame to draw.                          |
| out_pixels | Receives the borrowed full-canvas RGBA8 pixels. |
| err        | Optional error string, or null.                 |

**Returns**

True on success, false on invalid frame or bounds.

### mozzarella_compositor_init()

`b32 mozzarella_compositor_init (arena_t * arena, u32 width, u32 height, mozzarella_compositor_t * out, string * err)`

Initialize a transparent full-canvas compositor.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena  | The arena owning canvas storage.                                 |
| width  | The canvas width in pixels.                                      |
| height | The canvas height in pixels.                                     |
| out    | Receives the initialized compositor, or a zeroed value on error. |
| err    | Optional error string, or null.                                  |

**Returns**

True on success, false on invalid arguments or dimensions.

