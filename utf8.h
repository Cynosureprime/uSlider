#ifndef UTF8_H_INCLUDED
#define UTF8_H_INCLUDED

#include <stdint.h>

typedef uint32_t u8chr_t;

size_t fullchar(const char *s);
char *u8strncpy(char *dest, const char *src, size_t n);
size_t u8strlen(const char *s);
int u8next(char *txt, u8chr_t *ch);

#endif // UTF8_H_INCLUDED
