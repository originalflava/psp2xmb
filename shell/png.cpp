/* Minimal PNG reader/writer for images paf refuses (palette and interlaced
 * PNGs, as the system's ur0:appmeta icons are). The reader handles every
 * standard colour type at bit depth 1-8 (16 keeps the high byte), with or
 * without Adam7 interlacing; zlib comes from paf. The writer stores plain
 * RGBA, non-interlaced, uncompressed deflate: the format paf decodes. */
#include <limits>
#include <paf.h>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/clib.h>
#include <stdint.h>

#include "png.h"

using namespace paf;

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

static int paeth(int a, int b, int c) {
    int p = a + b - c, pa = p - a, pb = p - b, pc = p - c;
    if (pa < 0) pa = -pa;
    if (pb < 0) pb = -pb;
    if (pc < 0) pc = -pc;
    return pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
}

/* Undo the filter of one row in place; prev is NULL for the first row. */
static int unfilter(uint8_t *row, const uint8_t *prev, int bytes, int bpp, int type) {
    for (int i = 0; i < bytes; i++) {
        int a = i >= bpp ? row[i - bpp] : 0, b = prev ? prev[i] : 0, c = prev && i >= bpp ? prev[i - bpp] : 0;
        switch (type) {
        case 0: break;
        case 1: row[i] += a; break;
        case 2: row[i] += b; break;
        case 3: row[i] += (a + b) >> 1; break;
        case 4: row[i] += paeth(a, b, c); break;
        default: return -1;
        }
    }
    return 0;
}

struct Info {
    int w, h, depth, ctype, channels;
    uint8_t pal[256][4];
};

/* sample n of a row at bit depth d (scaled to 0..255 except for palette) */
static int sample(const uint8_t *row, int n, int d, int scale) {
    if (d == 8) return row[n];
    if (d == 16) return row[n * 2];
    int per = 8 / d, shift = 8 - d - (n % per) * d;
    int v = (row[n / per] >> shift) & ((1 << d) - 1);
    return scale ? v * 255 / ((1 << d) - 1) : v;
}

static void to_rgba(const Info &in, const uint8_t *row, int x, uint8_t *px) {
    int d = in.depth;
    switch (in.ctype) {
    case 0: px[0] = px[1] = px[2] = (uint8_t)sample(row, x, d, 1), px[3] = 255; break;
    case 2:
        for (int c = 0; c < 3; c++) px[c] = (uint8_t)sample(row, x * 3 + c, d, 1);
        px[3] = 255;
        break;
    case 3: {
        int i = sample(row, x, d, 0);
        for (int c = 0; c < 4; c++) px[c] = in.pal[i][c];
        break;
    }
    case 4: px[0] = px[1] = px[2] = (uint8_t)sample(row, x * 2, d, 1), px[3] = (uint8_t)sample(row, x * 2 + 1, d, 1); break;
    case 6:
        for (int c = 0; c < 4; c++) px[c] = (uint8_t)sample(row, x * 4 + c, d, 1);
        break;
    }
}

uint8_t *png_decode_rgba(const uint8_t *data, int len, int *w_out, int *h_out, int shrink) {
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    if (len < 33 || sceClibMemcmp(data, sig, 8) != 0) return NULL;
    Info in;
    sceClibMemset(&in, 0, sizeof in);
    for (int i = 0; i < 256; i++) in.pal[i][3] = 255;
    int interlace = 0;
    /* pass 1: header, palette, total IDAT size */
    int idat_total = 0;
    for (int p = 8; p + 12 <= len;) {
        uint32_t n = be32(data + p);
        const uint8_t *t = data + p + 4, *c = data + p + 8;
        if (n > (uint32_t)(len - p - 12)) return NULL;
        if (!sceClibMemcmp(t, "IHDR", 4)) {
            in.w = (int)be32(c), in.h = (int)be32(c + 4), in.depth = c[8], in.ctype = c[9], interlace = c[12];
        } else if (!sceClibMemcmp(t, "PLTE", 4)) {
            for (uint32_t i = 0; i < n / 3 && i < 256; i++)
                in.pal[i][0] = c[i * 3], in.pal[i][1] = c[i * 3 + 1], in.pal[i][2] = c[i * 3 + 2];
        } else if (!sceClibMemcmp(t, "tRNS", 4) && in.ctype == 3) {
            for (uint32_t i = 0; i < n && i < 256; i++) in.pal[i][3] = c[i];
        } else if (!sceClibMemcmp(t, "IDAT", 4)) {
            idat_total += (int)n;
        }
        p += 12 + (int)n;
    }
    static const int chans[7] = {1, 0, 3, 1, 2, 0, 4};
    if (in.w <= 0 || in.h <= 0 || in.w > 4096 || in.h > 4096 || in.ctype > 6 || !chans[in.ctype] && in.ctype != 0) return NULL;
    in.channels = chans[in.ctype];
    int bits = in.channels * in.depth;
    int bpp = bits < 8 ? 1 : bits / 8;

    /* passes: Adam7 or one full pass */
    static const int ax[7] = {0, 4, 0, 2, 0, 1, 0}, ay[7] = {0, 0, 4, 0, 2, 0, 1};
    static const int dx[7] = {8, 8, 4, 4, 2, 2, 1}, dy[7] = {8, 8, 8, 4, 4, 2, 2};
    int npass = interlace ? 7 : 1;
    int raw_size = 0;
    for (int ps = 0; ps < npass; ps++) {
        int pw = interlace ? (in.w - ax[ps] + dx[ps] - 1) / dx[ps] : in.w;
        int ph = interlace ? (in.h - ay[ps] + dy[ps] - 1) / dy[ps] : in.h;
        if (pw > 0 && ph > 0) raw_size += ph * (1 + (pw * bits + 7) / 8);
    }

    uint8_t *z = (uint8_t *)sce_paf_malloc(idat_total);
    uint8_t *raw = (uint8_t *)sce_paf_malloc(raw_size);
    int ow = shrink ? in.w / 2 : in.w, oh = shrink ? in.h / 2 : in.h;
    uint8_t *out = (uint8_t *)sce_paf_malloc(ow * oh * 4);
    if (!z || !raw || !out) goto fail;
    {
        int zp = 0;
        for (int p = 8; p + 12 <= len;) {
            uint32_t n = be32(data + p);
            if (!sceClibMemcmp(data + p + 4, "IDAT", 4)) {
                sceClibMemcpy(z + zp, data + p + 8, n);
                zp += (int)n;
            }
            p += 12 + (int)n;
        }
        int r = compress::Decompress(raw, raw_size, z, idat_total, compress::DecompressType_Zlib);
        if (r < 0) goto fail;
    }
    {
        uint8_t *row = raw;
        for (int ps = 0; ps < npass; ps++) {
            int pw = interlace ? (in.w - ax[ps] + dx[ps] - 1) / dx[ps] : in.w;
            int ph = interlace ? (in.h - ay[ps] + dy[ps] - 1) / dy[ps] : in.h;
            if (pw <= 0 || ph <= 0) continue;
            int rb = (pw * bits + 7) / 8;
            const uint8_t *prev = NULL;
            for (int y = 0; y < ph; y++) {
                if (unfilter(row + 1, prev, rb, bpp, row[0]) < 0) goto fail;
                int iy = interlace ? ay[ps] + y * dy[ps] : y;
                for (int x = 0; x < pw; x++) {
                    int ix = interlace ? ax[ps] + x * dx[ps] : x;
                    if (shrink && ((ix | iy) & 1)) continue;
                    int oxx = shrink ? ix / 2 : ix, oyy = shrink ? iy / 2 : iy;
                    if (oxx >= ow || oyy >= oh) continue;
                    to_rgba(in, row + 1, x, out + (oyy * ow + oxx) * 4);
                }
                prev = row + 1;
                row += 1 + rb;
            }
        }
    }
    sce_paf_free(z);
    sce_paf_free(raw);
    *w_out = ow;
    *h_out = oh;
    return out;
fail:
    if (z) sce_paf_free(z);
    if (raw) sce_paf_free(raw);
    if (out) sce_paf_free(out);
    return NULL;
}

/* ---------- writer ---------- */

static uint32_t s_crc_table[256];

static uint32_t crc(uint32_t c, const uint8_t *p, int n) {
    if (!s_crc_table[1])
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t v = i;
            for (int k = 0; k < 8; k++) v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1;
            s_crc_table[i] = v;
        }
    c ^= 0xFFFFFFFFu;
    for (int i = 0; i < n; i++) c = s_crc_table[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24), p[1] = (uint8_t)(v >> 16), p[2] = (uint8_t)(v >> 8), p[3] = (uint8_t)v; }

int png_write_rgba(const char *path, const uint8_t *rgba, int w, int h) {
    int raw = h * (1 + w * 4);
    int blocks = (raw + 65534) / 65535;
    int zlen = 2 + raw + blocks * 5 + 4;
    int total = 8 + 25 + 12 + zlen + 12;
    uint8_t *f = (uint8_t *)sce_paf_malloc(total);
    if (!f) return -1;
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    sceClibMemcpy(f, sig, 8);
    uint8_t *p = f + 8;
    put32(p, 13);
    sceClibMemcpy(p + 4, "IHDR", 4);
    put32(p + 8, (uint32_t)w);
    put32(p + 12, (uint32_t)h);
    p[16] = 8, p[17] = 6, p[18] = 0, p[19] = 0, p[20] = 0;
    put32(p + 21, crc(0, p + 4, 17));
    p += 25;
    put32(p, (uint32_t)zlen);
    sceClibMemcpy(p + 4, "IDAT", 4);
    uint8_t *z = p + 8;
    z[0] = 0x78, z[1] = 0x01;
    uint8_t *o = z + 2;
    uint32_t s1 = 1, s2 = 0;
    int left = raw, y = 0, x = -1; /* x = -1: the row's filter byte */
    while (left > 0) {
        int n = left > 65535 ? 65535 : left;
        left -= n;
        o[0] = left ? 0 : 1;
        o[1] = (uint8_t)n, o[2] = (uint8_t)(n >> 8), o[3] = (uint8_t)~n, o[4] = (uint8_t)(~n >> 8);
        o += 5;
        for (int i = 0; i < n; i++) {
            uint8_t b;
            if (x < 0) b = 0;
            else b = rgba[(y * w) * 4 + x];
            if (++x == w * 4) x = -1, y++;
            *o++ = b;
            s1 = (s1 + b) % 65521;
            s2 = (s2 + s1) % 65521;
        }
    }
    put32(o, s2 << 16 | s1);
    o += 4;
    put32(o, crc(0, p + 4, 4 + zlen));
    o += 4;
    put32(o, 0);
    sceClibMemcpy(o + 4, "IEND", 4);
    put32(o + 8, crc(0, o + 4, 4));
    o += 12;

    char tmp[160];
    sceClibSnprintf(tmp, sizeof tmp, "%s.tmp", path);
    SceUID fd = sceIoOpen(tmp, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    int r = -1;
    if (fd >= 0) {
        r = sceIoWrite(fd, f, (int)(o - f)) == (int)(o - f) ? 0 : -1;
        sceIoClose(fd);
        if (r == 0) {
            sceIoRemove(path);
            r = sceIoRename(tmp, path);
        } else {
            sceIoRemove(tmp);
        }
    }
    sce_paf_free(f);
    return r;
}
