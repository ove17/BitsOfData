/* CharTypes.h
 *
 * Shorthand for unsigned char and string, used for consistently typing
 * These types allow custom symbols as characters >= 0x80.
 */

#ifndef CHAR_TYPES_H
#define CHAR_TYPES_H

typedef unsigned char char8;
typedef const char8 *string8;
#define STR8(s) ((string8)(s))

#endif
