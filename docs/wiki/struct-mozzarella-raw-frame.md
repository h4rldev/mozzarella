# mozzarella_raw_frame Struct Reference

One codec-decoded frame rectangle before canvas composition.

`#include <compositor.h>`

## Data Fields

- const u8 \* pixels

- u32 x

- u32 y

- u32 width

- u32 height

- u32 delay_num

- u32 delay_den

- mozzarella_disposal_t disposal

- mozzarella_blend_t blend

## Detailed Description

One codec-decoded frame rectangle before canvas composition.

## Field Documentation

### blend

`mozzarella_blend_t mozzarella_raw_frame::blend`

Blend rule for this frame.

### delay_den

`u32 mozzarella_raw_frame::delay_den`

Delay denominator, nonzero.

### delay_num

`u32 mozzarella_raw_frame::delay_num`

Delay numerator.

### disposal

`mozzarella_disposal_t mozzarella_raw_frame::disposal`

Disposal after display.

### height

`u32 mozzarella_raw_frame::height`

Frame height in pixels.

### pixels

`const u8* mozzarella_raw_frame::pixels`

RGBA8 pixels for width by height.

### width

`u32 mozzarella_raw_frame::width`

Frame width in pixels.

### x

`u32 mozzarella_raw_frame::x`

Left edge on the canvas.

### y

`u32 mozzarella_raw_frame::y`

Top edge on the canvas.

The documentation for this struct was generated from the following file:

include/mozzarella/compositor.h
