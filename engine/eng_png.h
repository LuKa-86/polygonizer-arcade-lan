/* eng_png.h -- our own PNG reader (zlib for the inflate): 8 bits a channel, not interlaced. Used by the crosshair images, the launcher's box art and the bezels. */
#ifndef ENG_PNG_H
#define ENG_PNG_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <zlib.h>
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static int paeth(int a, int b, int c) { const int p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c); return pa <= pb && pa <= pc ? a : pb <= pc ? b : c; }
/* the file into RGBA (w * h * 4, free() it), at most max pixels a side; NULL + a reason */
static inline uint8_t *png_load(const char *path, int max, int *ow, int *oh, const char **why)
{
    *why = "cannot open the file";
    FILE *f = fopen(path, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET);
    *why = "not a PNG";
    if (n < 33 || n > (32 << 20)) { fclose(f); return NULL; }
    uint8_t *d = malloc((size_t)n); if (!d) { fclose(f); return NULL; }
    if (fread(d, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(d); return NULL; }
    fclose(f);
    static const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    if (memcmp(d, sig, 8)) { free(d); return NULL; }
    uint32_t w = 0, h = 0; int depth = 0, ctype = 0, interlace = 0, have_ihdr = 0;
    uint8_t pal[256][4]; int npal = 0; uint8_t trns_g[2] = { 0 }, trns_rgb[6] = { 0 }; int have_trns = 0;
    for (int i = 0; i < 256; i++) pal[i][0] = pal[i][1] = pal[i][2] = 0, pal[i][3] = 255;
    uint8_t *idat = NULL; size_t nidat = 0;
    for (long o = 8; o + 12 <= n; ) {
        const uint32_t len = be32(d + o); const uint8_t *t = d + o + 4, *c = d + o + 8;
        if (len > (uint32_t)(n - o - 12)) break;
        if (!memcmp(t, "IHDR", 4) && len >= 13) { w = be32(c); h = be32(c + 4); depth = c[8]; ctype = c[9]; interlace = c[12]; have_ihdr = 1; }
        else if (!memcmp(t, "PLTE", 4)) { npal = (int)(len / 3) > 256 ? 256 : (int)(len / 3); for (int i = 0; i < npal; i++) memcpy(pal[i], c + 3 * i, 3); }
        else if (!memcmp(t, "tRNS", 4)) {
            have_trns = 1;
            if (ctype == 3) for (uint32_t i = 0; i < len && i < 256; i++) pal[i][3] = c[i];
            else if (ctype == 0 && len >= 2) memcpy(trns_g, c, 2);
            else if (ctype == 2 && len >= 6) memcpy(trns_rgb, c, 6);
        } else if (!memcmp(t, "IDAT", 4)) {
            uint8_t *ni = realloc(idat, nidat + len); if (!ni) break;
            idat = ni; memcpy(idat + nidat, c, len); nidat += len;
        } else if (!memcmp(t, "IEND", 4)) break;
        o += 12 + (long)len;
    }
    free(d);
    const int ch = ctype == 0 ? 1 : ctype == 2 ? 3 : ctype == 3 ? 1 : ctype == 4 ? 2 : ctype == 6 ? 4 : 0;
    *why = "unsupported PNG (use 8 bits per channel, not interlaced)";
    if (!have_ihdr || !idat || depth != 8 || !ch || interlace) { free(idat); return NULL; }
    static char big[48]; snprintf(big, sizeof big, "too large (at most %d x %d)", max, max); *why = big;
    if (!w || !h || w > (uint32_t)max || h > (uint32_t)max) { free(idat); return NULL; }
    const size_t stride = (size_t)w * ch, raw_n = (stride + 1) * h;
    uint8_t *raw = malloc(raw_n), *rgba = malloc((size_t)w * h * 4);
    uLongf got = (uLongf)raw_n;
    *why = "damaged image data";
    if (!raw || !rgba || uncompress(raw, &got, idat, (uLong)nidat) != Z_OK || got != raw_n) { free(idat); free(raw); free(rgba); return NULL; }
    free(idat);
    uint8_t *prev = NULL;
    for (uint32_t y = 0; y < h; y++) {               /* undo the per-line filters */
        uint8_t *line = raw + y * (stride + 1), *px = line + 1; const int ft = line[0];
        for (size_t i = 0; i < stride; i++) {
            const int a = i >= (size_t)ch ? px[i - ch] : 0, b = prev ? prev[i] : 0, c = prev && i >= (size_t)ch ? prev[i - ch] : 0;
            px[i] = (uint8_t)(px[i] + (ft == 1 ? a : ft == 2 ? b : ft == 3 ? (a + b) / 2 : ft == 4 ? paeth(a, b, c) : 0));
        }
        prev = px;
        for (uint32_t x = 0; x < w; x++) {
            const uint8_t *s = px + x * ch; uint8_t *o = rgba + ((size_t)y * w + x) * 4;
            switch (ctype) {
            case 0: o[0] = o[1] = o[2] = s[0]; o[3] = have_trns && s[0] == trns_g[1] ? 0 : 255; break;
            case 2: o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; o[3] = have_trns && s[0] == trns_rgb[1] && s[1] == trns_rgb[3] && s[2] == trns_rgb[5] ? 0 : 255; break;
            case 3: memcpy(o, pal[s[0]], 4); break;
            case 4: o[0] = o[1] = o[2] = s[0]; o[3] = s[1]; break;
            default: memcpy(o, s, 4); break;
            }
        }
    }
    free(raw);
    *ow = (int)w; *oh = (int)h;
    return rgba;
}
/* and a writer: RGB, w x h, from the top row at px, stride bytes on (negative: the rows run upwards, as OpenGL reads them) */
static inline void png_put(FILE *f, const char *type, const uint8_t *d, uint32_t n)
{
    const uint8_t l[4] = { (uint8_t)(n >> 24), (uint8_t)(n >> 16), (uint8_t)(n >> 8), (uint8_t)n }; uLong c = crc32(crc32(0, NULL, 0), (const Bytef *)type, 4); if (n) c = crc32(c, d, n);
    const uint8_t e[4] = { (uint8_t)(c >> 24), (uint8_t)(c >> 16), (uint8_t)(c >> 8), (uint8_t)c }; fwrite(l, 1, 4, f); fwrite(type, 1, 4, f); if (n) fwrite(d, 1, n, f); fwrite(e, 1, 4, f);
}
static inline int png_save(const char *path, const uint8_t *px, int w, int h, long stride)
{
    const size_t raw_n = ((size_t)w * 3 + 1) * (size_t)h; uLongf zn = compressBound((uLong)raw_n); uint8_t *raw = malloc(raw_n), *z = malloc(zn); int ok = 0;
    if (raw && z) {
        for (int y = 0; y < h; y++) { uint8_t *o = raw + (size_t)y * ((size_t)w * 3 + 1); const uint8_t *s = px + y * stride; o[0] = 1; for (int i = 0; i < w * 3; i++) o[i + 1] = (uint8_t)(s[i] - (i > 2 ? s[i - 3] : 0)); }
        FILE *f = compress2(z, &zn, raw, (uLong)raw_n, 6) == Z_OK ? fopen(path, "wb") : NULL;
        if (f) {
            const uint8_t sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }, hd[13] = { (uint8_t)(w >> 24), (uint8_t)(w >> 16), (uint8_t)(w >> 8), (uint8_t)w, (uint8_t)(h >> 24), (uint8_t)(h >> 16), (uint8_t)(h >> 8), (uint8_t)h, 8, 2, 0, 0, 0 };
            fwrite(sig, 1, 8, f); png_put(f, "IHDR", hd, 13); png_put(f, "IDAT", z, (uint32_t)zn); png_put(f, "IEND", NULL, 0); ok = !ferror(f); ok &= fclose(f) == 0;
        }
    }
    free(raw); free(z); return ok;
}
#endif
