#ifndef MOZZARELLA_ERROR_H
#define MOZZARELLA_ERROR_H

/**
 * @file error.h
 * @brief Static error message helper.
 */

/***********************************/

#include <htils/basictypes.h>
#include <htils/string.h>

/***********************************/

/**
 * @brief Set an error to a static ASCII message.
 *
 * @details Does not allocate. If @p err is null or @p message is null, does
 * nothing. The caller must ensure @p message outlives @p err.
 *
 * @param err The error string to set, or null.
 * @param message The static message, or null.
 */
void mozzarella_error_set(string *err, const cstr *message);

#endif // !MOZZARELLA_ERROR_H
