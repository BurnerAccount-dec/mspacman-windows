/* jconfig.h for IJG libjpeg 6a, as it was built into libfmk.so: an ANSI C compiler, the decompression side only,
   "boolean" one byte wide (the library's jpeg_decompress_struct is 0x248 bytes with it on arm64). */
#define HAVE_PROTOTYPES
#define HAVE_UNSIGNED_CHAR
#define HAVE_UNSIGNED_SHORT
#undef void
#undef const
#undef CHAR_IS_UNSIGNED
#define HAVE_STDDEF_H
#define HAVE_STDLIB_H
#undef NEED_BSD_STRINGS
#undef NEED_SYS_TYPES_H
#undef NEED_FAR_POINTERS
#undef NEED_SHORT_EXTERNAL_NAMES
#undef INCOMPLETE_TYPES_BROKEN
#define HAVE_BOOLEAN
typedef unsigned char boolean;

#ifdef JPEG_INTERNALS
#undef RIGHT_SHIFT_IS_UNSIGNED
#endif
