#include "gfx.h"
#include "eadk.h"

#define BAND 20
static uint16_t fb[SW * BAND];
static int band_y;
static int ox, oy;
static int cx0 = 0, cy0 = 0, cx1 = SW, cy1 = SH;

void gfx_offset(int x, int y) { ox = x; oy = y; }
void gfx_noclip(void) { cx0 = 0; cy0 = 0; cx1 = SW; cy1 = SH; }
void gfx_clip(int x, int y, int w, int h) {
  x += ox; y += oy;
  cx0 = x < 0 ? 0 : x;
  cy0 = y < 0 ? 0 : y;
  cx1 = x + w > SW ? SW : x + w;
  cy1 = y + h > SH ? SH : y + h;
}
bool gfx_visible(int y, int h) { y += oy; return y < band_y + BAND && y + h > band_y; }

void gfx_render(void (*scene)(void)) {
  eadk_display_wait_for_vblank();
  for (band_y = 0; band_y < SH; band_y += BAND) {
    gfx_noclip();
    scene();
    eadk_rect_t r = {0, (uint16_t)band_y, SW, BAND};
    eadk_display_push_rect(r, fb);
  }
}

uint16_t mix(uint16_t a, uint16_t b, int t) {
  if (t < 0) t = 0;
  if (t > 256) t = 256;
  int ar = a >> 11, ag = (a >> 5) & 63, ab = a & 31;
  int br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;
  ar += ((br - ar) * t) >> 8;
  ag += ((bg - ag) * t) >> 8;
  ab += ((bb - ab) * t) >> 8;
  return (uint16_t)((ar << 11) | (ag << 5) | ab);
}

uint16_t hue(int h) {
  h %= 768;
  if (h < 0) h += 768;
  int t = h % 256;
  if (h < 256) return RGB(255 - t, t, 80);
  if (h < 512) return RGB(80, 255 - t, t);
  return RGB(t, 80, 255 - t);
}

int iatan2(int y, int x) {
  if (!x && !y) return 0;
  int ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
  int mn = ax < ay ? ax : ay, mx = ax < ay ? ay : ax;
  int z = mn * 1024 / mx;
  /* atan(z) en unités 1024/tour, approximation quadratique */
  int a = (128 * z + ((45 * z / 1024) * (1024 - z))) / 1024;
  if (ay > ax) a = 256 - a;
  if (x < 0) a = 512 - a;
  if (y < 0) a = 1024 - a;
  return a & 1023;
}

/* Remplit une ligne horizontale déjà exprimée en coordonnées écran. */
static void span(int x0, int x1, int y, uint16_t c) {
  if (y < cy0 || y >= cy1 || y < band_y || y >= band_y + BAND) return;
  if (x0 < cx0) x0 = cx0;
  if (x1 > cx1) x1 = cx1;
  uint16_t *p = fb + (y - band_y) * SW + x0;
  for (int x = x0; x < x1; x++) *p++ = c;
}

void blend(int x, int y, uint16_t c, int a) {
  x += ox; y += oy;
  if (x < cx0 || x >= cx1 || y < cy0 || y >= cy1 || y < band_y || y >= band_y + BAND) return;
  uint16_t *p = fb + (y - band_y) * SW + x;
  *p = a >= 256 ? c : mix(*p, c, a);
}
void pixel(int x, int y, uint16_t c) { blend(x, y, c, 256); }

/* Restreint les lignes [*a, *b[ à la bande courante. */
static void rows(int y, int *a, int *b) {
  int lo = band_y - (y + oy), hi = band_y + BAND - (y + oy);
  if (*a < lo) *a = lo;
  if (*b > hi) *b = hi;
}

void rect(int x, int y, int w, int h, uint16_t c) {
  int a = 0, b = h;
  rows(y, &a, &b);
  for (int j = a; j < b; j++) span(x + ox, x + ox + w, y + oy + j, c);
}

void rect_a(int x, int y, int w, int h, uint16_t c, int alpha) {
  int a = 0, b = h;
  rows(y, &a, &b);
  for (int j = a; j < b; j++)
    for (int i = 0; i < w; i++) blend(x + i, y + j, c, alpha);
}

void vgrad(int x, int y, int w, int h, uint16_t top, uint16_t bottom) {
  int a = 0, b = h;
  rows(y, &a, &b);
  for (int j = a; j < b; j++) span(x + ox, x + ox + w, y + oy + j, mix(top, bottom, j * 256 / h));
}

static int isqrt(int v) {
  int r = 0, bit = 1 << 28;
  while (bit > v) bit >>= 2;
  while (bit) {
    if (v >= r + bit) { v -= r + bit; r = (r >> 1) + bit; }
    else r >>= 1;
    bit >>= 2;
  }
  return r;
}

void rrect_grad(int x, int y, int w, int h, int r, uint16_t top, uint16_t bottom) {
  if (2 * r > w) r = w / 2;
  if (2 * r > h) r = h / 2;
  int a = 0, b = h;
  rows(y, &a, &b);
  for (int j = a; j < b; j++) {
    int k = j < r ? r - 1 - j : (j >= h - r ? j - (h - r) : -1);
    uint16_t c = top == bottom ? top : mix(top, bottom, j * 256 / h);
    if (k < 0) { span(x + ox, x + ox + w, y + oy + j, c); continue; }
    int dy = k * 16 + 8; /* au 1/16 de pixel, pour lisser le bord */
    int in = r * 16 - isqrt(r * r * 256 - dy * dy);
    int full = (in + 15) >> 4;
    span(x + ox + full, x + ox + w - full, y + oy + j, c);
    if (in & 15) {
      int al = (16 - (in & 15)) * 16;
      blend(x + full - 1, y + j, c, al);
      blend(x + w - full, y + j, c, al);
    }
  }
}
void rrect(int x, int y, int w, int h, int r, uint16_t c) { rrect_grad(x, y, w, h, r, c, c); }
void frame(int x, int y, int w, int h, int r, uint16_t border, uint16_t fill) {
  rrect(x, y, w, h, r, border);
  rrect(x + 2, y + 2, w - 4, h - 4, r > 2 ? r - 2 : 0, fill);
}

void disc(int cx, int cy, int r, uint16_t c) {
  int a = -r, b = r + 1;
  rows(cy, &a, &b);
  int R = r * 16 + 8;
  for (int j = a; j < b; j++) {
    int e = isqrt(R * R - j * j * 256) - 8; /* demi-largeur au 1/16 de pixel */
    if (e < 0) e = 0;
    int d = e >> 4;
    span(cx + ox - d, cx + ox + d + 1, cy + oy + j, c);
    if (e & 15) {
      blend(cx - d - 1, cy + j, c, (e & 15) * 16);
      blend(cx + d + 1, cy + j, c, (e & 15) * 16);
    }
  }
}
void glow(int cx, int cy, int r, uint16_t c, int strength) {
  int a = -r, b = r + 1, r2 = r * r;
  if (r <= 0) return;
  rows(cy, &a, &b);
  for (int j = a; j < b; j++)
    for (int i = -r; i <= r; i++) {
      int d = i * i + j * j;
      if (d < r2) blend(cx + i, cy + j, c, strength * (r2 - d) / r2);
    }
}

void line(int x0, int y0, int x1, int y1, uint16_t c, int thick) {
  int dx = x1 - x0, dy = y1 - y0;
  int n = (dx < 0 ? -dx : dx) > (dy < 0 ? -dy : dy) ? (dx < 0 ? -dx : dx) : (dy < 0 ? -dy : dy);
  if (!n) n = 1;
  for (int i = 0; i <= n; i++)
    rect(x0 + dx * i / n - thick / 2, y0 + dy * i / n - thick / 2, thick, thick, c);
}

static void tri(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c, int alpha) {
  int t;
#define SWAP(a, b) (t = a, a = b, b = t)
  if (y1 < y0) { SWAP(x0, x1); SWAP(y0, y1); }
  if (y2 < y0) { SWAP(x0, x2); SWAP(y0, y2); }
  if (y2 < y1) { SWAP(x1, x2); SWAP(y1, y2); }
  if (!gfx_visible(y0, y2 - y0 + 1)) return;
  for (int y = y0; y <= y2; y++) {
    int a = y2 == y0 ? x0 : x0 + (x2 - x0) * (y - y0) / (y2 - y0);
    int b = y < y1 ? x0 + (x1 - x0) * (y - y0) / (y1 - y0 ? y1 - y0 : 1)
                   : x1 + (x2 - x1) * (y - y1) / (y2 - y1 ? y2 - y1 : 1);
    if (a > b) SWAP(a, b);
    if (alpha >= 256) span(a + ox, b + ox + 1, y + oy, c);
    else {
      int sy = y + oy;
      if (sy < band_y || sy >= band_y + BAND) continue;
      if (a < -ox) a = -ox;
      if (b >= SW - ox) b = SW - ox - 1;
      for (int x = a; x <= b; x++) blend(x, y, c, alpha);
    }
  }
}
void triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c) {
  tri(x0, y0, x1, y1, x2, y2, c, 256);
}
void triangle_a(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c, int alpha) {
  tri(x0, y0, x1, y1, x2, y2, c, alpha);
}

static void glyph2(int x, int y, const font_t *f, int index, uint16_t c, uint16_t c2) {
  int stride = (f->w + 1) / 2;
  const uint8_t *d = f->data + index * stride * f->h;
  int a = 0, b = f->h;
  rows(y, &a, &b);
  for (int j = a; j < b; j++)
    for (int i = 0; i < f->w; i++) {
      int v = (d[j * stride + i / 2] >> ((i & 1) * 4)) & 15;
      if (v) blend(x + i, y + j, c == c2 ? c : mix(c, c2, j * 256 / f->h), v == 15 ? 256 : v * 17);
    }
}
static void glyph(int x, int y, const font_t *f, int index, uint16_t c) { glyph2(x, y, f, index, c, c); }

/* Décode l'UTF-8 vers l'index de glyphe (ASCII puis accents, voir make_assets.py). */
static int next_glyph(const char **s) {
  unsigned char c = (unsigned char)*(*s)++;
  if (c < 128) return c >= 32 ? c - 32 : 0;
  unsigned char d = (unsigned char)*(*s)++;
  static const uint8_t acc[] = {0xA9, 0xA8, 0xAA, 0xA0, 0xA2, 0xA7, 0xAE,
                                0xB4, 0xBB, 0xB9, 0x89, 0x88, 0x80};
  for (int i = 0; i < (int)sizeof acc; i++)
    if (acc[i] == d) return 95 + i;
  return '?' - 32;
}

int text_w(const char *s, const font_t *f) {
  int n = 0;
  while (*s) { next_glyph(&s); n++; }
  return n * f->w;
}
void text(int x, int y, const char *s, const font_t *f, uint16_t c) {
  if (!gfx_visible(y, f->h)) return;
  while (*s) { glyph(x, y, f, next_glyph(&s), c); x += f->w; }
}
void text_c(int cx, int y, const char *s, const font_t *f, uint16_t c) { text(cx - text_w(s, f) / 2, y, s, f, c); }
void text_sh(int cx, int y, const char *s, const font_t *f, uint16_t c) {
  text_c(cx + 1, y + 2, s, f, BLACK);
  text_c(cx, y, s, f, c);
}
void text_gold(int cx, int y, const char *s, const font_t *f) {
  int x = cx - text_w(s, f) / 2;
  if (!gfx_visible(y - 2, f->h + 5)) return;
  while (*s) {
    int g = next_glyph(&s);
    for (int k = 0; k < 4; k++) glyph(x + (k == 0 ? -2 : k == 1 ? 2 : 0), y + (k == 2 ? -2 : k == 3 ? 3 : 0), f, g, RGB(80, 25, 5));
    glyph2(x, y, f, g, RGB(255, 250, 200), RGB(230, 140, 10));
    x += f->w;
  }
}
void suit(int x, int y, int s, bool big, uint16_t c) {
  const font_t *f = big ? &font_suit_b : &font_suit_s;
  if (gfx_visible(y, f->h)) glyph(x, y, f, s, c);
}

char *s_str(char *p, const char *s) {
  while (*s) *p++ = *s++;
  *p = 0;
  return p;
}
char *s_int(char *p, int32_t v) {
  char tmp[12];
  int n = 0;
  uint32_t u = v < 0 ? -(uint32_t)v : (uint32_t)v;
  if (v < 0) *p++ = '-';
  do { tmp[n++] = (char)('0' + u % 10); u /= 10; } while (u);
  while (n) *p++ = tmp[--n];
  *p = 0;
  return p;
}
char *s_mult(char *p, int32_t centi) {
  p = s_str(p, "x");
  p = s_int(p, centi / 100);
  *p++ = '.';
  *p++ = (char)('0' + centi / 10 % 10);
  *p++ = (char)('0' + centi % 10);
  *p = 0;
  return p;
}
