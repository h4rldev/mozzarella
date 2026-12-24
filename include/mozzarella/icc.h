#ifndef MOZZARELLA_ICC_H
#define MOZZARELLA_ICC_H

/**
 * @file icc.h
 * @brief Internal ICC profile conversion to sRGB.
 */

/***********************************/

#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/types.h>

/***********************************/

/** Maximum embedded ICC profile size accepted from container chunks. */
#define MOZZARELLA_ICC_MAX_BYTES (1u << 23)

/**
 * @brief Convert an image in place from an embedded RGB ICC profile to sRGB.
 *
 * @details RGB channels are converted with perceptual intent while every
 * alpha byte is copied unchanged. Null or empty profile data, and malformed,
 * non-RGB, or unusable profiles, leave @p image unchanged and return true so
 * optional color metadata never fails image decoding. Image dimensions are
 * revalidated against @ref MOZZARELLA_MAX_PIXELS before any transform is
 * created. On invalid image arguments @p err receives a short static ASCII
 * message when non-null.
 *
 * @param image The image to convert in place.
 * @param profile The encoded ICC profile bytes, or null.
 * @param profile_size The size of @p profile in bytes.
 * @param err Optional error string, or null.
 *
 * @return True on conversion or fallback, false on invalid image arguments.
 */
b32 mozzarella_icc_apply(mozzarella_image_t *image, const u8 *profile,
                         u64 profile_size, string *err);

#endif // !MOZZARELLA_ICC_H
