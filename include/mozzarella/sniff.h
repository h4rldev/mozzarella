#ifndef MOZZARELLA_SNIFF_H
#define MOZZARELLA_SNIFF_H

/**
 * @file sniff.h
 * @brief Byte format sniffing.
 */

/***********************************/

#include <htils/basictypes.h>

#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Select a codec descriptor from encoded bytes.
 *
 * @details Formats with magic signatures are checked first. Weak formats such
 * as TGA run last with conservative header validation.
 *
 * @param bytes The encoded image bytes.
 * @param size The size of @p bytes in bytes.
 *
 * @return The matching codec descriptor, or null.
 */
const mozzarella_codec_t *mozzarella_sniff(const u8 *bytes, u64 size);

#endif // !MOZZARELLA_SNIFF_H
