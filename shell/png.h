#ifndef XMBSHELL_PNG_H
#define XMBSHELL_PNG_H

#include <stdint.h>

/* RGBA pixels (paf heap) or NULL; shrink: keep every shrink-th pixel (0 or 1: full size). */
uint8_t *png_decode_rgba(const uint8_t *data, int len, int *w, int *h, int shrink);
/* plain RGBA PNG, written through a temp file; 0 on success */
int png_write_rgba(const char *path, const uint8_t *rgba, int w, int h);

#endif
