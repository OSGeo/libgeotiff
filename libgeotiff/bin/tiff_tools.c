/*
 * Shared helpers for libtiff command line tools.
 */

/* First, as it may select 64-bit file offsets, which has no effect once a
 * system header has been included.  Without them, a file opened here could
 * not grow beyond 2 GiB on some 32-bit systems. */

#include "tiff_tools.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "xtiffio.h"

/* Cygwin can use the Win32 file functions, but does so only on request. */
#if defined(_WIN32) && !defined(__CYGWIN__)
#include <windows.h>
#include <io.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

static
uint64_t _TIFFMultiply64(TIFF *tif, uint64_t first, uint64_t second,
                         const char *where)
{
    if (second && first > UINT64_MAX / second)
    {
        TIFFErrorExtR(tif, where, "Integer overflow in %s", where);
        return 0;
    }

    return first * second;
}

static
tmsize_t _TIFFCastUInt64ToSSize(TIFF *tif, uint64_t val, const char *module)
{
    if (val > (uint64_t)TIFF_TMSIZE_T_MAX)
    {
        if (tif != NULL && module != NULL)
        {
            TIFFErrorExtR(tif, module, "Integer overflow");
        }
        return 0;
    }
    return (tmsize_t)val;
}

int TIFFToolsParseMemoryLimitMiB(const char *arg, tmsize_t *limit)
{
    char *end = NULL;
    const char *p;
    unsigned long long value;
    uint64_t bytes;
    tmsize_t limit_value;

    if (arg == NULL || limit == NULL)
    {
        return 0;
    }

    p = arg;
    while (*p != '\0' && isspace((unsigned char)*p))
    {
        ++p;
    }
    if (*p == '-')
    {
        return 0;
    }

    errno = 0;
    value = strtoull(p, &end, 0);

    while (*end != '\0' && isspace((unsigned char)*end))
    {
        ++end;
    }

    if (errno != 0 || end == p || *end != '\0')
    {
        return 0;
    }

    bytes = _TIFFMultiply64(NULL, (uint64_t)value, (uint64_t)1024U * 1024U,
                            "memory limit");
    if (bytes == 0 && value != 0)
    {
        return 0;
    }

    limit_value = _TIFFCastUInt64ToSSize(NULL, bytes, "memory limit");
    if (limit_value == 0 && bytes != 0)
    {
        return 0;
    }

    *limit = limit_value;
    return 1;
}

/* Whether only white space follows *p; the end of a whole-string number. */
static int OnlySpaceFollows(const char *p)
{
    while (*p != '\0' && isspace((unsigned char)*p))
    {
        ++p;
    }
    return *p == '\0';
}

/* Whether @p str is white space, then (if @p sign_ok, or for '+') a sign,
 * then a digit or a decimal point. This lets strtol() and strtod() be given
 * only numbers: they would also accept "inf", "nan" and, for strtoull(), a
 * minus sign, which it negates. */
static int StartsWithNumber(const char *str, int sign_ok)
{
    const char *p = str;
    while (*p != '\0' && isspace((unsigned char)*p))
    {
        ++p;
    }
    if (*p == '+' || (sign_ok && *p == '-'))
    {
        ++p;
    }
    return *p == '.' || isdigit((unsigned char)*p);
}

int TIFFToolsParseInt64(const char *str, const char **end, int64_t min,
                        int64_t max, int64_t *value)
{
    char *stop = NULL;
    long long v;

    if (str == NULL || value == NULL || !StartsWithNumber(str, 1))
    {
        return 0;
    }
    errno = 0;
    v = strtoll(str, &stop, 10);
    if (errno != 0 || stop == str || (end == NULL && !OnlySpaceFollows(stop)))
    {
        return 0;
    }
    if (v < min || v > max)
    {
        return 0;
    }
    *value = (int64_t)v;
    if (end != NULL)
    {
        *end = stop;
    }
    return 1;
}

int TIFFToolsParseUInt64(const char *str, const char **end, uint64_t min,
                         uint64_t max, uint64_t *value)
{
    char *stop = NULL;
    unsigned long long v;

    if (str == NULL || value == NULL || !StartsWithNumber(str, 0))
    {
        return 0;
    }
    errno = 0;
    v = strtoull(str, &stop, 10);
    if (errno != 0 || stop == str || (end == NULL && !OnlySpaceFollows(stop)))
    {
        return 0;
    }
    if (v < min || v > max)
    {
        return 0;
    }
    *value = (uint64_t)v;
    if (end != NULL)
    {
        *end = stop;
    }
    return 1;
}

int TIFFToolsParseInt(const char *str, const char **end, int min, int max,
                      int *value)
{
    int64_t v;

    if (value == NULL || !TIFFToolsParseInt64(str, end, min, max, &v))
    {
        return 0;
    }
    *value = (int)v;
    return 1;
}

int TIFFToolsParseUInt16(const char *str, const char **end, uint16_t min,
                         uint16_t max, uint16_t *value)
{
    int64_t v;

    if (value == NULL || !TIFFToolsParseInt64(str, end, min, max, &v))
    {
        return 0;
    }
    *value = (uint16_t)v;
    return 1;
}

int TIFFToolsParseUInt32(const char *str, const char **end, uint32_t min,
                         uint32_t max, uint32_t *value)
{
    int64_t v;

    if (value == NULL || !TIFFToolsParseInt64(str, end, min, max, &v))
    {
        return 0;
    }
    *value = (uint32_t)v;
    return 1;
}

int TIFFToolsParseDouble(const char *str, const char **end, double min,
                         double max, double *value)
{
    char *stop = NULL;
    double v;

    if (str == NULL || value == NULL || !StartsWithNumber(str, 1))
    {
        return 0;
    }
    errno = 0;
    v = strtod(str, &stop);
    if (stop == str || (end == NULL && !OnlySpaceFollows(stop)))
    {
        return 0;
    }
    /* Overflow gives an infinity; underflow gives a value near zero, which
     * the range check handles as any other. */
    if ((errno == ERANGE && isinf(v)) || !(v >= min && v <= max))
    {
        return 0;
    }
    *value = v;
    if (end != NULL)
    {
        *end = stop;
    }
    return 1;
}

int TIFFToolsParseFloat(const char *str, const char **end, float min, float max,
                        float *value)
{
    double v;

    if (value == NULL ||
        !TIFFToolsParseDouble(str, end, (double)min, (double)max, &v))
    {
        return 0;
    }
    *value = (float)v;
    return 1;
}

/* Whether a suboption number ended where the next suboption starts. */
static int AtSuboptEnd(const char *end) { return *end == ':' || *end == '\0'; }

int TIFFToolsParseSuboptInt(const char *str, int min, int max, int *value)
{
    const char *end = NULL;
    int v;

    if (value == NULL || !TIFFToolsParseInt(str, &end, min, max, &v) ||
        !AtSuboptEnd(end))
    {
        return 0;
    }
    *value = v;
    return 1;
}

int TIFFToolsParseSuboptUInt16(const char *str, uint16_t min, uint16_t max,
                               uint16_t *value)
{
    const char *end = NULL;
    uint16_t v;

    if (value == NULL || !TIFFToolsParseUInt16(str, &end, min, max, &v) ||
        !AtSuboptEnd(end))
    {
        return 0;
    }
    *value = v;
    return 1;
}

int TIFFToolsParseSuboptDouble(const char *str, double min, double max,
                               double *value)
{
    const char *end = NULL;
    double v;

    if (value == NULL || !TIFFToolsParseDouble(str, &end, min, max, &v) ||
        !AtSuboptEnd(end))
    {
        return 0;
    }
    *value = v;
    return 1;
}

int TIFFToolsParseRowsPerStrip(const char *str, uint32_t *value)
{
    int64_t v;

    if (value == NULL || !TIFFToolsParseInt64(str, NULL, -1, UINT32_MAX, &v))
    {
        return 0;
    }
    *value = (uint32_t)v;
    return 1;
}

int TIFFToolsOutputRemovable(const char *path, int appending)
{
    struct stat st;

    if (path == NULL)
    {
        return 0;
    }
#if defined(_WIN32) && !defined(__CYGWIN__)
    DWORD attributes = GetFileAttributesA(path);
    if (attributes != INVALID_FILE_ATTRIBUTES &&
        (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
    {
        return 0;
    }
    if (stat(path, &st) != 0)
#else
    if (lstat(path, &st) != 0)
#endif
    {
        return errno == ENOENT;
    }
    if (appending)
    {
        return 0;
    }
    return (st.st_mode & S_IFMT) == S_IFREG;
}

TIFF *TIFFToolsOpenOutput(const char *path, const char *mode,
                          TIFFOpenOptions *opts, int *removable)
{
    const int appending = mode[0] == 'a';

    if (path == NULL)
    {
        *removable = 0;
        TIFFError("TIFFOpen", "Missing output path");
        return NULL;
    }

    *removable = TIFFToolsOutputRemovable(path, appending);
    if (*removable)
    {
        /* Exclusive creation identifies a new file even if writing the TIFF
         * header fails during TIFFFdOpenExt(). */
#if defined(_WIN32) && !defined(__CYGWIN__)
        HANDLE fd = CreateFileA(path, GENERIC_READ | GENERIC_WRITE,
                                FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                                CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        if (fd != INVALID_HANDLE_VALUE)
        {
            /* TIFFFdOpenExt() takes a native handle in this configuration. */
            TIFF *output_tif =
                XTIFFFdOpenExt((int)(intptr_t)fd, path, mode, opts);
            if (output_tif == NULL)
            {
                CloseHandle(fd);
                (void)remove(path);
            }
            return output_tif;
        }
#else
        int flags = O_RDWR | O_CREAT | O_EXCL;
#ifdef O_BINARY
        flags |= O_BINARY;
#endif
#ifdef O_CLOEXEC
        flags |= O_CLOEXEC;
#endif
#ifdef O_NOINHERIT
        flags |= O_NOINHERIT;
#endif
        int fd = open(path, flags, 0666);
        if (fd >= 0)
        {
            TIFF *output_tif = XTIFFFdOpenExt(fd, path, mode, opts);
            if (output_tif == NULL)
            {
                close(fd);
                (void)remove(path);
            }
            return output_tif;
        }
#endif
        *removable = TIFFToolsOutputRemovable(path, appending);
    }

    /* Existing outputs are opened, and truncated unless appending, as usual.
     * This also reports why a new file could not be created. */
    return XTIFFOpenExt(path, mode, opts);
}
