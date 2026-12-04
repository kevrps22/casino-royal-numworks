/* Roue de la fortune : 24 secteurs, retour théorique 95 %. */
#include "casino.h"

static const uint8_t SEG[24] = {0, 15, 0, 12, 0, 20, 0, 12, 0, 15, 0, 30,
                                0, 12, 0, 15, 0, 20, 0, 12, 0, 15, 0, 50}; /* en dixièmes */
#define SPIN_T 120
#define R 88
static int state, t, angle, from, delta, seg;
static int32_t bet, won;

static void enter(void) { state = 0; angle = 0; won = -1; }

/* Secteur situé sous le repère (en haut = 768). */
static int under_pointer(void) { return ((768 - angle) & 1023) * 24 / 1024; }

static void update(void) {
  if (state == 0) {
    angle = (angle + 1) & 1023;
    stake_keys(true);
    if (hit_ok() && (bet = take_bet())) {
      seg = rnd(24);
      int target = 768 - (seg * 1024 + 512) / 24 + rnd(30) - 15;
      from = angle;
      delta = 4 * 1024 + ((target - from) & 1023);
      state = 1;
      t = 0;
      won = -1;
    }
    return;
  }
  int before = under_pointer();
  t++;
  float r = 1.0f - (float)t / SPIN_T;
  angle = (from + delta - (int)((float)delta * r * r * r)) & 1023;
  if (before != under_pointer()) burst(160, 38, 1, WHITE, 16);
  if (t >= SPIN_T) {
    state = 0;
    won = bet * SEG[under_pointer()] / 10;
    pay(won, bet);
    if (won > bet) burst(160, 60, 40, 0, 52);
  }
}

static uint16_t seg_color(int k) {
  switch (SEG[k]) {
    case 0: return (k & 2) ? RGB(45, 40, 70) : RGB(70, 62, 100);
    case 12: return BLUE;
    case 15: return GREEN;
    case 20: return ORANGE;
    case 30: return PINK;
    default: return GOLD;
  }
}

static void label(char *buf, int v) {
  char *p = s_str(buf, "x");
  p = s_int(p, v / 10);
  if (v % 10) { p = s_str(p, "."); s_int(p, v % 10); }
}

static void draw(void) {
  const int cx = 160, cy = 128;
  char buf[16];
  table_bg(RGB(90, 25, 110), DARK);
  glow(cx, cy, 125, state ? hue((int)ticks * 30) : GOLD, 90);
  disc(cx, cy, R + 7, GOLD_D);
  disc(cx, cy, R + 5, GOLD);
  for (int j = -R; j <= R; j++) {
    if (!gfx_visible(cy + j, 1)) continue;
    for (int i = -R; i <= R; i++) {
      int d = i * i + j * j;
      if (d > R * R) continue;
      int a = (iatan2(j, i) - angle) & 1023;
      uint16_t c = seg_color(a * 24 / 1024);
      if ((a * 24) % 1024 < 40) c = GOLD;
      else if (d < 50 * 50) c = mix(c, BLACK, 70);
      pixel(cx + i, cy + j, c);
    }
  }
  for (int k = 0; k < 24; k++) {
    if (!SEG[k]) continue;
    int a = angle + (k * 1024 + 512) / 24;
    label(buf, SEG[k]);
    text_sh(cx + icos(a) * 67 / 1024, cy + isin(a) * 67 / 1024 - 6, buf, &font_small, WHITE);
  }
  for (int k = 0; k < 24; k++) { /* ampoules du pourtour */
    int a = k * 1024 / 24;
    bool on = (k + ticks / (state ? 2 : 8)) % 3 == 0;
    disc(cx + icos(a) * (R + 3) / 1024, cy + isin(a) * (R + 3) / 1024, 2, on ? WHITE : RGB(120, 80, 10));
  }
  disc(cx, cy, 27, GOLD);
  disc(cx, cy, 23, DARK);
  int k = under_pointer();
  if (SEG[k]) label(buf, SEG[k]);
  else s_str(buf, "x0");
  text_c(cx, cy - 10, buf, &font_big, SEG[k] ? seg_color(k) : GREY);
  triangle(cx - 11, 28, cx + 11, 28, cx, 52, WHITE);
  triangle(cx - 7, 30, cx + 7, 30, cx, 46, RED);
  stake_badge(4, 200);
  if (won >= 0 && !state) {
    if (won) { s_int(s_str(buf, "+"), won); text_gold(278, 200, buf, &font_big); }
    else text_sh(278, 200, "Raté !", &font_big, RED);
  }
  hints(state ? "..." : "OK : tourner  haut/bas : mise");
}
static bool leave(void) { return !state; }
const game_t game_wheel = {"Roue de la fortune", RGB(160, 70, 190), enter, update, draw, leave};
