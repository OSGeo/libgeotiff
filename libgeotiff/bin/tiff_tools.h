/*
 * Shared helpers for libtiff command line tools.
 */

#ifndef TIFF_TOOLS_H
#define TIFF_TOOLS_H

#include "tiffio.h"

/* For the limits that callers pass to the parsing functions. */
#include <float.h>
#include <limits.h>

#ifdef __cplusplus
extern "C"
{
#endif

    int TIFFToolsParseMemoryLimitMiB(const char *arg, tmsize_t *limit);

    /*
     * Parse a number from @p str, replacing atoi(), atol() and atof(),
     * which do not report errors.  White space and a sign may precede the
     * number, which is decimal for the integer functions.  If @p end is
     * NULL, only white space may follow the number; otherwise *end is set
     * to the first character after it, for the caller to check, as for a
     * suboption such as "lzw:2".  Return 1 and set *value if the number is
     * present, representable and within [@p min, @p max]; otherwise return
     * 0 and leave *value and *end unchanged.
     */
    int TIFFToolsParseInt64(const char *str, const char **end, int64_t min,
                            int64_t max, int64_t *value);
    int TIFFToolsParseUInt64(const char *str, const char **end, uint64_t min,
                             uint64_t max, uint64_t *value);
    int TIFFToolsParseInt(const char *str, const char **end, int min, int max,
                          int *value);
    int TIFFToolsParseUInt16(const char *str, const char **end, uint16_t min,
                             uint16_t max, uint16_t *value);
    int TIFFToolsParseUInt32(const char *str, const char **end, uint32_t min,
                             uint32_t max, uint32_t *value);
    int TIFFToolsParseDouble(const char *str, const char **end, double min,
                             double max, double *value);
    int TIFFToolsParseFloat(const char *str, const char **end, float min,
                            float max, float *value);

    /*
     * Parse a number in a list of suboptions, such as the 90 in
     * "jpeg:90:r": as above, but the number must be followed by ':' or the
     * end of @p str.
     */
    int TIFFToolsParseSuboptInt(const char *str, int min, int max, int *value);
    int TIFFToolsParseSuboptUInt16(const char *str, uint16_t min, uint16_t max,
                                   uint16_t *value);
    int TIFFToolsParseSuboptDouble(const char *str, double min, double max,
                                   double *value);

    /*
     * Parse a rows-per-strip option: 0 or more, or -1, which the tools
     * document as "the whole image in one strip" and which is returned as
     * (uint32_t)-1.  The whole of @p str must be the number.
     */
    int TIFFToolsParseRowsPerStrip(const char *str, uint32_t *value);

    /*
     * Whether a run that fails may remove its output file @p path; call it
     * before opening the output.  True when @p path does not exist yet, so
     * that the run creates it, or names a regular file that is not opened
     * for appending (@p appending nonzero).  An existing file that is
     * appended to, and anything that is not a regular file, such as
     * /dev/null, a FIFO or a symbolic link, is never removed.  False when
     * @p path is NULL, as an operand missing from the command line is.
     */
    int TIFFToolsOutputRemovable(const char *path, int appending);

    /*
     * Open the output file @p path as TIFFOpenExt() does with @p mode, which
     * is "w" or "a" and any flags, and @p opts, which may be NULL.  Set
     * *removable to whether the run may remove the file if it fails later,
     * as TIFFToolsOutputRemovable() describes.  Return NULL on error, after
     * reporting it.  There is then nothing for the caller to remove: a file
     * that this function created is removed, for example when the header
     * cannot be written, and one that existed before is kept.
     */
    TIFF *TIFFToolsOpenOutput(const char *path, const char *mode,
                              TIFFOpenOptions *opts, int *removable);

#ifdef __cplusplus
}
#endif

#endif
