#include "common.h"
#include <stddef.h>
#include <stdint.h>
#include "kernel_utils.h"

void putchar(char ch){
    sbi_call(ch, 0, 0, 0, 0, 0, 0, 1);
    return;
}

long getchar(void) {
    struct sbiret ret = sbi_call(0, 0, 0, 0, 0, 0, 0, 2);
    return ret.error;
}

void puts(const char* str){
    size_t index = 0;
    while(str[index] != '\0'){
        putchar(str[index]);
        index++;
    }
    return;
}

void *memset(void *ptr, char num, size_t n){
    char *ref = ptr;
    for(size_t i = 0; i<n; i++){
        ref[i] = num;
    }
    return ptr;
}

void *memcpy(void *dst, const void *src, size_t n){
    for(size_t i = 0; i < n; i++){
        ((char *)dst)[i] = ((char *)src)[i];
    }
    
    return dst;
}

char *strcpy(char *dst, const char *src){
    for(size_t i = 0; src[i] != 0x00; i++){
        ((char *)dst)[i] = ((char *)src)[i];
    }
}

void *memmove(void *dst, const void *src, size_t n){
    //forward copying
    if((uintptr_t) dst < (uintptr_t) src){
        for(size_t i = 0; i<n;i++){
            ((char *)dst)[i] = ((char *)src)[i];
        }
    }
    else{
        for(size_t i = 0; i<n;i++){
            ((char *)dst)[n - (i + 1)] = ((char *)src)[n - (i + 1)];
        }
    }
    return dst;
}

int strcmp(const char *s1, const char *s2){
    while (*s1 && *s2) {
        if (*s1 != *s2)
            break;
        s1++;
        s2++;
    }
    return *(unsigned char *)s1 - *(unsigned char *)s2;
}

void printf(const char *fmt, ...) {
    va_list vargs;
    va_start(vargs, fmt);

    while (*fmt) {
        if (*fmt == '%') {
            fmt++; // Skip '%'
            switch (*fmt) { // Read the next character
                case '\0': // '%' at the end of the format string
                    putchar('%');
                    goto end;
                case '%': // Print '%'
                    putchar('%');
                    break;
                case 's': { // Print a NULL-terminated string.
                    const char *s = va_arg(vargs, const char *);
                    while (*s) {
                        putchar(*s);
                        s++;
                    }
                    break;
                }
                case 'd': { // Print an integer in decimal.
                    int value = va_arg(vargs, int);
                    unsigned magnitude = value; // https://github.com/nuta/operating-system-in-1000-lines/issues/64
                    if (value < 0) {
                        putchar('-');
                        magnitude = -magnitude;
                    }

                    unsigned divisor = 1;
                    while (magnitude / divisor > 9)
                        divisor *= 10;

                    while (divisor > 0) {
                        putchar('0' + magnitude / divisor);
                        magnitude %= divisor;
                        divisor /= 10;
                    }

                    break;
                }
                case 'x': { // Print an integer in hexadecimal.
                    unsigned value = va_arg(vargs, unsigned);
                    for (int i = 7; i >= 0; i--) {
                        unsigned nibble = (value >> (i * 4)) & 0xf;
                        putchar("0123456789abcdef"[nibble]);
                    }
                }
            }
        } else {
            putchar(*fmt);
        }

        fmt++;
    }

end:
    va_end(vargs);
}