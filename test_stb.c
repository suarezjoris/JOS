#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_STDLIB
#define STBI_ASSERT(x) ((void)(x))

typedef unsigned long long size_t;

void *stb_malloc(size_t size);
void *stb_realloc_sized(void *ptr, size_t oldsz, size_t newsz);
void stb_free(void *ptr);

#define STBI_MALLOC(sz) stb_malloc(sz)
#define STBI_REALLOC_SIZED(p,o,n) stb_realloc_sized(p,o,n)
#define STBI_FREE(p) stb_free(p)

double pow(double x, double y) { return 0; }
double ldexp(double x, int exp) { return 0; }
int abs(int j) { return j < 0 ? -j : j; }

void *memset(void *s, int c, size_t n) {
    unsigned char *p = s;
    while (n--) *p++ = (unsigned char)c;
    return s;
}
void *memcpy(void *dest, const void *src, size_t n) {
    unsigned char *d = dest;
    const unsigned char *s = src;
    while (n--) *d++ = *s++;
    return dest;
}
int strncmp(const char *s1, const char *s2, size_t n) {
    while (n && *s1 && (*s1 == *s2)) { ++s1; ++s2; --n; }
    if (n == 0) return 0;
    return *(const unsigned char *)s1 - *(const unsigned char *)s2;
}

#include "stb_image.h"

int main() { return 0; }
