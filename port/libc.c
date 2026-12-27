/* The few C functions that kui uses. A module can't reach the add-in's. */
#include "py/dynruntime.h"

#undef memcpy
#undef memmove
#undef memset

void *memcpy(void *dest, void const *src, size_t n)
{
    return mp_fun_table.memmove_(dest, src, n);
}
void *memmove(void *dest, void const *src, size_t n)
{
    return mp_fun_table.memmove_(dest, src, n);
}
void *memset(void *s, int c, size_t n)
{
    return mp_fun_table.memset_(s, c, n);
}
size_t strlen(char const *s)
{
    size_t n = 0;
    while(s[n])
        n++;
    return n;
}
int strcmp(char const *a, char const *b)
{
    while(*a && *a == *b)
        a++, b++;
    return (unsigned char)*a - (unsigned char)*b;
}
int strncmp(char const *a, char const *b, size_t n)
{
    while(n && *a && *a == *b)
        a++, b++, n--;
    return n ? (unsigned char)*a - (unsigned char)*b : 0;
}
char *strchr(char const *s, int c)
{
    for(;; s++) {
        if(*s == (char)c)
            return (char *)s;
        if(!*s)
            return NULL;
    }
}
char *strcpy(char *dest, char const *src)
{
    char *d = dest;
    while((*d++ = *src++)) {}
    return dest;
}

int memcmp(void const *a, void const *b, size_t n)
{
    unsigned char const *x = a, *y = b;
    for(; n; x++, y++, n--)
        if(*x != *y) return *x - *y;
    return 0;
}
