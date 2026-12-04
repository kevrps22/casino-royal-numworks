/* Rendu par bandes : la scène est redessinée pour chaque bande de 320x20 pixels,
 * ce qui donne une image sans scintillement avec seulement ~13 Ko de RAM. */
#ifndef GFX_H
#define GFX_H
#include <stdbool.h>
#include <stdint.h>

#define SW 320
#define SH 240
#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

#define WHITE RGB(255, 255, 255)
#define BLACK RGB(0, 0, 0)
#define GOLD RGB(255, 205, 60)
#define GOLD_D RGB(165, 115, 20)
#define RED RGB(225, 40, 65)
#define GREEN RGB(40, 200, 100)
#define BLUE RGB(50, 130, 255)
#define PURPLE RGB(165, 80, 235)
#define CYAN RGB(60, 220, 235)
#define ORANGE RGB(255, 135, 35)
#define PINK RGB(255, 80, 170)
#define GREY RGB(130, 135, 150)
#define DARK RGB(18, 14, 34)

typedef struct {
  uint8_t w, h;
  const uint8_t *data; /* alpha 4 bits */
} font_t;
extern const font_t font_small, font_big, font_huge, font_suit_s, font_suit_b;
extern const int16_t sin_table[1024];

/* Angles sur 1024 unités par tour, résultat sur [-1024, 1024]. */
static inline int isin(int a) { return sin_table[a & 1023]; }
static inline int icos(int a) { return sin_table[(a + 256) & 1023]; }
int iatan2(int y, int x);

void gfx_render(void (*scene)(void));
void gfx_offset(int x, int y);
void gfx_clip(int x, int y, int w, int h);
void gfx_noclip(void);
bool gfx_visible(int y, int h);

uint16_t mix(uint16_t a, uint16_t b, int t); /* t : 0 = a, 256 = b */
uint16_t hue(int h);                         /* arc-en-ciel, h sur 0..767 */

void pixel(int x, int y, uint16_t c);
void blend(int x, int y, uint16_t c, int a);
void rect(int x, int y, int w, int h, uint16_t c);
void rect_a(int x, int y, int w, int h, uint16_t c, int a);
void vgrad(int x, int y, int w, int h, uint16_t top, uint16_t bottom);
void rrect(int x, int y, int w, int h, int r, uint16_t c);
void rrect_grad(int x, int y, int w, int h, int r, uint16_t top, uint16_t bottom);
void frame(int x, int y, int w, int h, int r, uint16_t border, uint16_t fill);
void disc(int cx, int cy, int r, uint16_t c);
void glow(int cx, int cy, int r, uint16_t c, int strength);
void line(int x0, int y0, int x1, int y1, uint16_t c, int thick);
void triangle(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c);
void triangle_a(int x0, int y0, int x1, int y1, int x2, int y2, uint16_t c, int alpha);

int text_w(const char *s, const font_t *f);
void text(int x, int y, const char *s, const font_t *f, uint16_t c);
void text_c(int cx, int y, const char *s, const font_t *f, uint16_t c);
void text_sh(int cx, int y, const char *s, const font_t *f, uint16_t c); /* centré + ombre */
void text_gold(int cx, int y, const char *s, const font_t *f); /* titre doré contouré */
void suit(int x, int y, int s, bool big, uint16_t c);

/* Petit formateur sans libc. */
char *s_str(char *p, const char *s);
char *s_int(char *p, int32_t v);
char *s_mult(char *p, int32_t centi); /* 250 -> "x2.50" */
#endif
