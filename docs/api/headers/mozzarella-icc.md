# include/mozzarella/icc.h File Reference

Internal ICC profile conversion to sRGB.

    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Macros

- \#define MOZZARELLA_ICC_MAX_BYTES   (1u \<\< 23)

## Functions

- b32 mozzarella_icc_apply (mozzarella_image_t \*image, const u8 \*profile, u64 profile_size, string \*err)

  Convert an image in place from an embedded RGB ICC profile to sRGB.

## Detailed Description

Internal ICC profile conversion to sRGB.

## Macro Definition Documentation

### MOZZARELLA_ICC_MAX_BYTES

`#define MOZZARELLA_ICC_MAX_BYTES (1u << 23)`

Maximum embedded ICC profile size accepted from container chunks.

## Function Documentation

### mozzarella_icc_apply()

`b32 mozzarella_icc_apply (mozzarella_image_t * image, const u8 * profile, u64 profile_size, string * err)`

Convert an image in place from an embedded RGB ICC profile to sRGB.

RGB channels are converted with perceptual intent while every alpha byte is copied unchanged. Null or empty profile data, and malformed, non-RGB, or unusable profiles, leave `image` unchanged and return true so optional color metadata never fails image decoding. Image dimensions are revalidated against MOZZARELLA_MAX_PIXELS before any transform is created. On invalid image arguments `err` receives a short static ASCII message when non-null.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| image        | The image to convert in place.          |
| profile      | The encoded ICC profile bytes, or null. |
| profile_size | The size of `profile` in bytes.         |
| err          | Optional error string, or null.         |

**Returns**

True on conversion or fallback, false on invalid image arguments.

