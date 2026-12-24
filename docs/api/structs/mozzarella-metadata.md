# mozzarella_metadata Struct Reference

Header-only image metadata returned by mozzarella_probe.

`#include <types.h>`

## Data Fields

- const cstr \* codec

- u32 width

- u32 height

- u32 frame_count

- u32 loop_count

- u8 orientation

## Detailed Description

Header-only image metadata returned by mozzarella_probe.

## Field Documentation

### codec

`const cstr* mozzarella_metadata::codec`

Static format name, or null on failure.

### frame_count

`u32 mozzarella_metadata::frame_count`

Frames in one cycle, nonzero.

### height

`u32 mozzarella_metadata::height`

Image or canvas height in pixels, nonzero.

### loop_count

`u32 mozzarella_metadata::loop_count`

Total cycles; 0 means infinite.

### orientation

`u8 mozzarella_metadata::orientation`

EXIF-style orientation 1 through 8, or 0.

### width

`u32 mozzarella_metadata::width`

Image or canvas width in pixels, nonzero.

The documentation for this struct was generated from the following file:

include/mozzarella/types.h
