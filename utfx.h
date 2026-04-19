#ifndef UTFX_H
#define UTFX_H

#if __has_include(<stdio.h>)
    #include <stdio.h>

    #define __nullptr NULL

    typedef size_t utfx_size_t;
#else
    #define __nullptr ((void*)0)

    typedef unsigned long utfx_size_t;
    #define size_t utfx_size_t
#endif

#if __has_include(<stdio.h>)
    #include <stdlib.h>

    #define UTFX_malloc(__size) malloc(__size)
    #define UTFX_free(__ptr)    free(__ptr)

    typedef size_t utfx_size_t;
#else
    #define UTFX_malloc(__size) utfx_libc.__malloc(__size)
    #define UTFX_free(__ptr)    utfx_libc.__free(__ptr)
#endif

#if __has_include(<string.h>)
    #include <string.h>

    #define UTFX_memcpy(__dest, __src, __n) memcpy(__dest, __src, __n)
    #define UTFX_memset(__s, __c, __n)      memset(__s, __c, __n)
    #define UTFX_strlen(__s)                strlen(__s)
#else
    #define UTFX_memcpy(__dest, __src, __n) utfx_libc.__memcpy(__dest, __src, __n)
    #define UTFX_memset(__s, __c, __n)      utfx_libc.__memset(__s, __c, __n)
    #define UTFX_strlen(__s)                utfx_libc.__strlen(_s)
#endif

#if __has_include(<stdint.h>)
    #include <stdint.h>

    typedef uint64_t ulong_t;
    typedef uint32_t uint_t;
    typedef uint16_t ushort_t;
    typedef uint8_t  uchar_t;
    
    typedef int64_t long_t;
    typedef int32_t int_t;
    typedef int16_t short_t;
    typedef int8_t  char_t;
#else

#endif

#define UTFX_ALLOCATED_WITH_MALLOC 1
#define UTFX_BE_FLAG 2
#define UTFX_LE_FLAG 0

typedef uint_t   utfx32_char_t;
typedef ushort_t utfx16_char_t;
typedef uchar_t  utfx08_char_t;

typedef enum {
    UTFX_ERR_OK,
    UTFX_ERR_INVALID_ARG,
    UTFX_ERR_INVALID_CHAR,
    UTFX_ERR_MALLOC
} utfx_err_t;

struct utfx_libc_t {
    /**< <string.h> extern API */
    void*  (*__memcpy)(void*, void*, size_t);
    void*  (*__memset)(void*, int, size_t);
    size_t (*__strlen)(const char*);

    /**< <stdlib.h> extern API */
    void* (*__malloc)(size_t);
    void  (*__free)  (void*);
};

struct utfx_t {
    size_t size; /**< Size in bytes to convert to utfx08_char_t[] */
    size_t len;  /**< Number of UTFX chars */
    uint_t flags;
};

struct utfx32_t {
    struct utfx_t propertys;
    utfx32_char_t *utf32_str; /**< Pointer to buffer (static or dynamic buffer) */
};

struct utfx16_t {
    struct utfx_t propertys;
    utfx16_char_t *utf16_str; /**< Pointer to buffer (static or dynamic buffer) */
};

struct utfx08_t {
    struct utfx_t propertys;
    utfx08_char_t *utfx_str; /**< Pointer to buffer (static or dynamic buffer) */
};

void utfx_start(struct utfx_libc_t *__libc);
void utfx08_free(struct utfx08_t *utf08);
void utfx16_free(struct utfx16_t *utf16);

utfx_err_t utfx_check_string(const char *str);
utfx_err_t utfx_string_to_utfx08(struct utfx08_t *utf08, utfx08_char_t *extern_buf, size_t buf_sz, const char *str);
utfx_err_t utfx_string_to_utfx16(struct utfx16_t *utf16, utfx08_char_t *extern_buf, size_t buf_sz, const char *str, int endian);
char* utfx_utfx08_to_string(struct utfx08_t *utf08, char *out, size_t size);

int utfx_char_check(const uchar_t *ustr, size_t len);

#endif // UTFX_H
