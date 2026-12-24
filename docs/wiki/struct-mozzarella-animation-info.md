# mozzarella_animation_info Struct Reference

Animation metadata shared by all batches of one call.

`#include <types.h>`

## Data Fields

- u32 width

- u32 height

- u32 frame_count

- u32 loop_count

## Detailed Description

Animation metadata shared by all batches of one call.

## Field Documentation

### frame_count

`u32 mozzarella_animation_info::frame_count`

Total frames in one cycle, nonzero.

### height

`u32 mozzarella_animation_info::height`

Canvas height in pixels, nonzero.

### loop_count

`u32 mozzarella_animation_info::loop_count`

Total cycles; 0 means infinite.

### width

`u32 mozzarella_animation_info::width`

Canvas width in pixels, nonzero.

The documentation for this struct was generated from the following file:

include/mozzarella/types.h
