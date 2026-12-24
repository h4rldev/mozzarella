# mozzarella_frame Struct Reference

One composited frame in a callback batch.

`#include <types.h>`

## Data Fields

- const u8 \* pixels

- u32 delay_num

- u32 delay_den

## Detailed Description

One composited frame in a callback batch.

## Field Documentation

### delay_den

`u32 mozzarella_frame::delay_den`

Frame delay denominator, nonzero.

### delay_num

`u32 mozzarella_frame::delay_num`

Frame delay numerator.

### pixels

`const u8* mozzarella_frame::pixels`

Borrowed full-canvas RGBA8 pixels.

The documentation for this struct was generated from the following file:

include/mozzarella/types.h
