#include "utfx.h"

int main(){
    utfx_start(__nullptr);

    const char *str = "maçã";
    struct utfx08_t utf08 = { 0 };
    utfx08_char_t buffer[32] = { 0 };
    
    utfx_err_t err = utfx_string_to_utfx08(&utf08, buffer, 32, str);

    if(err){
        printf("err: %d\n", err);
        return -1;
    }

    printf("UTF (%ld, %ld)\n\n", utf08.propertys.len, utf08.propertys.size);

    for(size_t i = 0; i < utf08.propertys.len; i++){
        printf("%02X\n", utf08.utfx_str[i]);
    }

    char buf_str[32] = { 0 };
    char *nstr = utfx_utfx08_to_string(&utf08, buf_str, 32);

    printf("\nnstr: %s | %ld\n", nstr, strlen(nstr));
    utfx08_free(&utf08);
}
