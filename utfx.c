#include "utfx.h"

#define utfx_check_len(s, l)            \
    l = UTFX_strlen(s);                 \
                                        \
    if(!l){                             \
        return UTFX_ERR_INVALID_ARG;    \
    }

struct utfx_libc_t utfx_libc;

/**< Internal "libc" functions prototypes */
void *utfx_memcpy(void *__dest, void *__src, size_t __n);
void *utfx_memset(void *__s, int __c, size_t __n);
void *utfx_malloc(size_t __size); /**< Just return NULL */
void  utfx_free(void *__ptr);     /**< Nothing effect */

/**< Private functions */
int utfx_char_check(const uchar_t *ustr, size_t len);
int utfx_char_08bits(uchar_t c);
int utfx_char_16bits(const uchar_t *ustr);
int utfx_char_24bits(const uchar_t *ustr);
int utfx_char_32bits(const uchar_t *ustr);

void utfx_start(struct utfx_libc_t *__libc){
    utfx_libc.__memcpy = utfx_memcpy;
    utfx_libc.__memset = utfx_memset;
    utfx_libc.__malloc = utfx_malloc;
    utfx_libc.__free   = utfx_free;

    if(!__libc){
        return;
    }

    if(__libc->__memcpy){
        utfx_libc.__memcpy = __libc->__memcpy;
    }

    if(__libc->__memset){
        utfx_libc.__memset = __libc->__memset;
    }

    if(__libc->__malloc){
        utfx_libc.__malloc = __libc->__malloc;
    }

    if(__libc->__free){
        utfx_libc.__free = __libc->__free;
    }
}

utfx_err_t utfx_check_string(const char *str){
    if(!str){
        return UTFX_ERR_INVALID_ARG;
    }
    
    size_t len = 0;
    utfx_check_len(str, len);
    
    const uchar_t *ustr = (const uchar_t*)str;
    size_t offset = 0;

    while(offset < len){
        int off = utfx_char_check(ustr + offset, len - offset);

        if(!off){
            return UTFX_ERR_INVALID_CHAR;
        }

        offset += off;
    }

    return UTFX_ERR_OK;
}

utfx_err_t utfx_string_to_utfx08(struct utfx08_t *utf08, utfx08_char_t *extern_buf, size_t buf_sz, const char *str){
    if(!utf08 || (extern_buf && !buf_sz) || !str){
        return UTFX_ERR_INVALID_ARG;
    }

    size_t len = 0;
    utfx_check_len(str, len);
    UTFX_memset(utf08, 0, sizeof(struct utfx08_t));

    if(!extern_buf){
        utf08->utfx_str = UTFX_malloc(len + 1);

        if(!utf08->utfx_str){
            return UTFX_ERR_MALLOC;
        }

        utf08->propertys.len = len;
        utf08->propertys.size = len;
        utf08->propertys.flags = UTFX_ALLOCATED_WITH_MALLOC;
        buf_sz = len;
    }

    else {
        utf08->utfx_str = extern_buf;
        utf08->propertys.len = len;
        utf08->propertys.size = len;
    }

    UTFX_memset(utf08->utfx_str, 0, len + 1);
    
    const uchar_t *ustr = (const uchar_t*)str;
    size_t offset = 0;

    while(offset < len){
        int off = utfx_char_check(ustr + offset, len - offset);

        if(!off){
            return UTFX_ERR_INVALID_CHAR;
        }

        memcpy(utf08->utfx_str + offset, ustr + offset, off);
        utf08->propertys.len -= off - 1;
        offset += off;
    }

    return UTFX_ERR_OK;
}

utfx_err_t utfx_string_to_utfx16(struct utfx16_t *utf16, utfx08_char_t *extern_buf, size_t buf_sz, const char *str, int endian){
    if(!utf16 || (extern_buf && !buf_sz) || !str){
        return UTFX_ERR_INVALID_ARG;
    }

    size_t len = 0;
    utfx_check_len(str, len);
    UTFX_memset(utf16, 0, sizeof(struct utfx16_t));

    if(endian != UTFX_BE_FLAG){
        endian = 0;
    }

    if(!extern_buf){
        buf_sz = len * 2;
        utf16->utf16_str = (utfx16_char_t*)UTFX_malloc(buf_sz);

        if(!utf16->utf16_str){
            return UTFX_ERR_INVALID_CHAR;
        }

        utf16->propertys.len = buf_sz / 2;
        utf16->propertys.size = buf_sz;
        utf16->propertys.flags = UTFX_ALLOCATED_WITH_MALLOC;
    }

    else {
        if(buf_sz == 1){
            return UTFX_ERR_INVALID_ARG;
        }

        buf_sz = buf_sz - (len % 2);

        if(buf_sz < len){
            len = buf_sz;
        }

        utf16->propertys.len = buf_sz / 2;
        utf16->propertys.size = buf_sz;
    }

    utf16->propertys.flags |= endian;
    UTFX_memset(utf16->utf16_str, 0, buf_sz);

    const uchar_t *ustr = (const uchar_t*)str;
    size_t offset = 0;
    size_t off16b = 0;

    while(offset < len){
        int off = utfx_char_check(ustr + offset, len - offset);

        if(!off || off >= 3){
            return UTFX_ERR_INVALID_CHAR;
        }

        uchar_t char_0 = ustr[offset];
        uchar_t char_1 = off == 2 ? ustr[offset + 1] : 0;

        if(endian != UTFX_BE_FLAG){
            char_0 = char_1;
            char_1 = ustr[offset];
        }

        utf16->utf16_str[off16b++] = ((ushort_t)char_0 << 8) | char_1;
        offset += off;
    }

    return UTFX_ERR_OK;
}

char* utfx_utfx08_to_string(struct utfx08_t *utf08, char *out, size_t size){
    if(!utf08 || (out && !size) || !utf08->utfx_str || !utf08->propertys.size){
        return __nullptr;
    }

    size_t src_len = utf08->propertys.size;
    size_t copy_len;
    
    char *_out;

    if(out){
        copy_len = (src_len < size - 1) ? src_len : size - 1;
        _out = out;
    } 
    
    else {
        copy_len = src_len;
        _out = (char*)UTFX_malloc(copy_len + 1);

        if(!_out){
            return __nullptr;
        }
    }

    UTFX_memcpy(_out, utf08->utfx_str, copy_len);
    _out[copy_len] = '\0';

    if(out && size > copy_len){
        UTFX_memset(_out + copy_len, 0, size - copy_len);
    }

    return _out;
}

char* utfx_utfx16_to_string(struct utfx16_t *utf16, char *out, size_t size){
    if(!utf16 || (out && !size) || !utf16->utf16_str || !utf16->propertys.size){
        return __nullptr;
    }

    
}

void utfx08_free(struct utfx08_t *utf08){
    if(!utf08 || !utf08->utfx_str || !(utf08->propertys.flags & UTFX_ALLOCATED_WITH_MALLOC)){
        return;
    }

    UTFX_free(utf08->utfx_str);
    UTFX_memset(utf08, 0, sizeof(*utf08));
}

void utfx16_free(struct utfx16_t *utf16){
    if(!utf16 || !utf16->utf16_str || !(utf16->propertys.flags & UTFX_ALLOCATED_WITH_MALLOC)){
        return;
    }

    UTFX_free(utf16->utf16_str);
    UTFX_memset(utf16, 0, sizeof(*utf16));
}

int utfx_char_check(const uchar_t *ustr, size_t len){
    if(len >= 4 && utfx_char_32bits(ustr)){
        return 4;
    }

    if(len >= 3 && utfx_char_24bits(ustr)){
        return 3;
    }

    if(len >= 2 && utfx_char_16bits(ustr)){
        return 2;
    }

    if(utfx_char_08bits(*ustr)){
        return 1;
    }

    return 0;
}

int utfx_char_08bits(uchar_t c){
    return (c <= 0x7F);
}

int utfx_char_16bits(const uchar_t *ustr){
    if((ustr[0] & 0xE0) != 0xC0){
        return 0;
    }

    return ((ustr[1] & 0xC0) == 0x80);
}

int utfx_char_24bits(const uchar_t *ustr){
    if((ustr[0] & 0xF0) != 0xE0){
        return 0;
    }

    for(int i = 1; i <= 2; i++){
        if((ustr[i] & 0xC0) != 0x80){
            return 0;
        }
    }

    return 1;
}

int utfx_char_32bits(const uchar_t *ustr){
    if((ustr[0] & 0xF8) != 0xF0){
        return 0;
    }

    for(int i = 1; i <= 3; i++){
        if((ustr[i] & 0xC0) != 0x80){
            return 0;
        }
    }

    return 1;
}

void *utfx_memcpy(void *__dest, void *__src, size_t __n){
    if(!__dest || !__src){
        return __nullptr;
    }

    uchar_t *_d = (uchar_t*)__dest;
    uchar_t *_s = (uchar_t*)__src;

    for(size_t i = 0; i < __n; i++){
        _d[i] = _s[i];
    }

    return __dest;
}

void *utfx_memset(void *__s, int __c, size_t __n){
    if(!__s){
        return __nullptr;
    }

    uchar_t *_s = (uchar_t*)__s;

    for(size_t i = 0; i < __n; i++){
        _s[i] = __c;
    }
}

void *utfx_malloc(size_t __size){
    return __nullptr;
}

void utfx_free(void *__ptr){
    return;
}
