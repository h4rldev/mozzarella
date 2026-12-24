# mozzarella_compositor Struct Reference

Reusable full-canvas compositor.

`#include <compositor.h>`

## Data Fields

- arena_t \* arena

- u32 width

- u32 height

- u8 \* canvas

- u8 \* previous

- b32 has_previous

- b32 has_disposal

- mozzarella_disposal_t disposal

- u32 disposal_x

- u32 disposal_y

- u32 disposal_width

- u32 disposal_height

## Detailed Description

Reusable full-canvas compositor.

## Field Documentation

### arena

`arena_t* mozzarella_compositor::arena`

Arena owning canvas and previous buffers.

### canvas

`u8* mozzarella_compositor::canvas`

Current full-canvas RGBA8 pixels.

### disposal

`mozzarella_disposal_t mozzarella_compositor::disposal`

Pending disposal rule.

### disposal_height

`u32 mozzarella_compositor::disposal_height`

Pending disposal height.

### disposal_width

`u32 mozzarella_compositor::disposal_width`

Pending disposal width.

### disposal_x

`u32 mozzarella_compositor::disposal_x`

Pending disposal x.

### disposal_y

`u32 mozzarella_compositor::disposal_y`

Pending disposal y.

### has_disposal

`b32 mozzarella_compositor::has_disposal`

True when a pending disposal must run first.

### has_previous

`b32 mozzarella_compositor::has_previous`

True when previous holds a snapshot.

### height

`u32 mozzarella_compositor::height`

Canvas height in pixels.

### previous

`u8* mozzarella_compositor::previous`

Saved canvas for previous disposal, or null.

### width

`u32 mozzarella_compositor::width`

Canvas width in pixels.

The documentation for this struct was generated from the following file:

include/mozzarella/compositor.h
