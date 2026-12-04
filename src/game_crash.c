/* La fusée (crash) : encaisser avant l'explosion. */
#include "casino.h"

enum { BET, FLY, CRASH };
static int state, t;
static float mult, target;
static int32_t bet, won;
static int cashed_at; /* en centièmes, 0 = pas encaissé */
static int history[6], nhist;

static void enter(void) { state = BET; t = 0; mult = 1.0f; cashed_at = 0; }

/* Point d'explosion : P(>= m) = 0,97 / m. */
static float crash_point(void) {
  float u = (float)rnd(1000000) / 1000000.0f;
  float m = 0.97f / (1.0f - u);
  return m < 1.0f ? 1.0f : (m > 500.0f ? 500.0f : m);
}

/* Position de la fusée : monte puis reste près du coin haut droit. */
static void rocket_pos(int *x, int *y) {
  int p = t > 90 ? 90 : t;
  *x = 30 + p * 230 / 90;
  *y = 196 - p * p * 130 / 8100;
  if (state == FLY) *y += isin(t * 50) * 3 / 1024;
}

static void update(void) {
  if (state == BET) {
    stake_keys(true);
    if (hit_ok() && (bet = take_bet())) {
      state = FLY;
      t = 0;
      mult = 1.0f;
      cashed_at = 0;
      target = crash_point();
    }
    return;
  }
  if (state == FLY) {
    t++;
    mult *= 1.0f + 0.0045f + (t > 150 ? 0.004f : 0.0f) + (t > 300 ? 0.008f : 0.0f);
    int x, y;
    rocket_pos(&x, &y);
    if (!cashed_at && hit_ok() && mult < target) {
      cashed_at = (int)(mult * 100.0f);
      won = (int32_t)((int64_t)bet * cashed_at / 100);
      pay(won, bet);
      burst(x, y, 30, GOLD, 40);
    }
    if (mult >= target) {
      mult = target;
      state = CRASH;
      t = t > 90 ? 90 : t;
      rocket_pos(&x, &y);
      burst(x, y, 50, ORANGE, 56);
      burst(x, y, 25, RED, 32);
      burst(x, y, 20, WHITE, 70);
      if (!cashed_at) shake(16);
      for (int i = 5; i > 0; i--) history[i] = history[i - 1];
      history[0] = (int)(target * 100.0f);
      if (nhist < 6) nhist++;
    } else if (t % 2 == 0) {
      burst(x - 14, y + 8, 1, t % 4 ? ORANGE : GOLD, 14);
    }
    return;
  }
  stake_keys(true);
  if (hit_ok()) enter();
}

static void draw_rocket(int x, int y) {
  /* fusée inclinée vers le haut à droite */
  int fl = 8 + (int)(ticks * 5 % 9);
  triangle(x - 9, y + 2, x - 9 - fl, y + 9 + fl / 2, x - 2, y + 9, ORANGE);
  triangle(x - 8, y + 4, x - 8 - fl / 2, y + 8 + fl / 3, x - 4, y + 8, GOLD);
  triangle(x - 12, y - 4, x - 2, y - 2, x - 8, y + 6, RED);
  triangle(x + 4, y + 12, x + 2, y + 2, x - 6, y + 8, RED);
  for (int i = 0; i < 9; i++) disc(x - 6 + i * 2, y + 5 - i * 4 / 3, 6, WHITE);
  triangle(x + 8, y - 10, x + 18, y - 14, x + 14, y - 2, RED);
  disc(x + 5, y - 3, 3, BLUE);
  pixel(x + 4, y - 4, WHITE);
}

static void draw(void) {
  char buf[40];
  vgrad(-4, -4, SW + 8, SH + 8, RGB(6, 6, 24), RGB(50, 18, 80));
  int speed = state == FLY ? t : (int)ticks / 4;
  for (int i = 0; i < 60; i++) {
    int layer = 1 + i % 3;
    int x = ((i * 149 - speed * layer * 2) % SW + SW) % SW;
    int y = 24 + (i * 83 + speed * layer) % 196;
    rect(x, y, layer == 3 ? 2 : 1, layer == 3 ? 2 : 1, mix(DARK, WHITE, 60 + layer * 60));
    if (state == FLY && layer == 3 && t > 40) line(x, y, x + 6, y - 3, GREY, 1);
  }
  disc(285, 52, 15, RGB(215, 215, 190)); /* lune */
  disc(280, 48, 4, RGB(180, 180, 160));
  disc(290, 58, 3, RGB(180, 180, 160));

  uint16_t curve = state == CRASH && !cashed_at ? RED : (cashed_at ? GREEN : ORANGE);
  if (state != BET) {
    int p = t > 90 ? 90 : t, px = 30, py = 196;
    for (int i = 3; i <= p; i += 3) {
      int x = 30 + i * 230 / 90, y = 196 - i * i * 130 / 8100;
      for (int k = px; k < x; k += 2) rect_a(k, py, 2, 200 - py, curve, 45);
      line(px, py, x, y, curve, 3);
      px = x;
      py = y;
    }
  }
  rect(24, 200, 280, 1, GREY);
  int x, y;
  rocket_pos(&x, &y);
  if (state == BET) {
    x = 52;
    y = 182 + isin((int)ticks * 16) * 3 / 1024;
  }
  if (state != CRASH) draw_rocket(x, y);

  for (int i = 0; i < nhist; i++) {
    s_mult(buf, history[i]);
    rrect(6 + i * 52, 27, 48, 15, 7, history[i] >= 200 ? RGB(20, 100, 55) : RGB(110, 25, 40));
    text_c(30 + i * 52, 28, buf, &font_small, WHITE);
  }

  if (state == BET) {
    text_gold(160, 62, "LA FUSÉE", &font_huge);
    text_sh(160, 106, "Encaisse avant l'explosion !", &font_small, WHITE);
    button(160, 132, 130, "OK : DÉCOLLER", GREEN, true);
    stake_badge(112, 204);
    hints("OK : miser  haut/bas : mise  Retour");
    return;
  }
  s_mult(buf, (int)(mult * 100.0f));
  uint16_t mc = state == CRASH && !cashed_at ? RED : (cashed_at ? GREEN : WHITE);
  glow(130, 78, 46, mc, 50);
  text_sh(130, 60, buf, &font_huge, mc);
  if (cashed_at) {
    char *p = s_str(buf, "Encaissé ");
    p = s_mult(p, cashed_at);
    p = s_str(p, " : +");
    s_int(p, won);
    text_sh(130, 100, buf, &font_small, GREEN);
  } else if (state == FLY) {
    s_int(s_str(buf, "Gain : "), (int32_t)((float)bet * mult));
    text_sh(130, 100, buf, &font_small, GOLD);
  }
  if (state == FLY) {
    if (!cashed_at) button(160, 202, 170, "OK : ENCAISSER", GREEN, true);
    hints(cashed_at ? "La fusée continue..." : "OK : encaisser maintenant");
  } else {
    text_sh(130, 118, "BOUM !", &font_big, ORANGE);
    button(160, 202, 130, "OK : REJOUER", BLUE, true);
    hints("OK : nouvelle manche  Retour : menu");
  }
}

static bool leave(void) { return state != FLY; }
const game_t game_crash = {"Fusée", RGB(230, 90, 40), enter, update, draw, leave};
