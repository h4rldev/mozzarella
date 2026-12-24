/***********************************/

#include <lcms2.h>

#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/error.h>
#include <mozzarella/icc.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Suppress Little CMS diagnostic output.
 *
 * @param context Unused Little CMS context.
 * @param code Unused Little CMS error code.
 * @param message Unused error message.
 */
static void icc_silent_error(cmsContext context, cmsUInt32Number code,
                             const char *message) {
  (void)context;
  (void)code;
  (void)message;
}

//
//
//

b32 mozzarella_icc_apply(mozzarella_image_t *image, const u8 *profile,
                         u64 profile_size, string *err) {
  if (!image) {
    mozzarella_error_set(err, "output image is null");
    return false;
  }

  if (!image->pixels || image->width == 0 || image->height == 0) {
    mozzarella_error_set(err, "invalid ICC image");
    return false;
  }

  u64 pixels = (u64)image->width * (u64)image->height;
  if (pixels > (u64)MOZZARELLA_MAX_PIXELS) {
    mozzarella_error_set(err, "image exceeds pixel limit");
    return false;
  }

  if (!profile || profile_size == 0 || profile_size > (u64)UINT32_MAX)
    return true;

  cmsContext context = cmsCreateContext(null, null);
  if (!context)
    return true;

  cmsSetLogErrorHandlerTHR(context, icc_silent_error);

  cmsHPROFILE input =
      cmsOpenProfileFromMemTHR(context, profile, (cmsUInt32Number)profile_size);
  cmsHPROFILE srgb = null;
  cmsHTRANSFORM transform = null;

  if (!input)
    goto cleanup;

  if (cmsGetColorSpace(input) != cmsSigRgbData)
    goto cleanup;

  srgb = cmsCreate_sRGBProfileTHR(context);
  if (!srgb)
    goto cleanup;

  transform =
      cmsCreateTransformTHR(context, input, TYPE_RGBA_8, srgb, TYPE_RGBA_8,
                            INTENT_PERCEPTUAL, cmsFLAGS_COPY_ALPHA);
  if (!transform)
    goto cleanup;

  cmsDoTransform(transform, image->pixels, image->pixels,
                 (cmsUInt32Number)pixels);

cleanup:
  if (transform)
    cmsDeleteTransform(transform);
  if (srgb)
    cmsCloseProfile(srgb);
  if (input)
    cmsCloseProfile(input);

  cmsDeleteContext(context);
  return true;
}
