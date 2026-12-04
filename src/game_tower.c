/* La tour : un piège par étage sur trois cases, gain x1,5 par étage. */
#include "casino.h"

#define FLOORS 8
enum { BET, PLAY, LOST, WON };
static int state, level, cur, trap[FLOORS], chosen[FLOORS];
static int32_t bet, won;

static void enter(void) { state = BET; level = 0; cur = 1; }
static int mult_centi(int k) {
  float m = 97.0f;
  for (int i = 0; i < k; i++) m *= 1.5f;
  return (int)m;
}
static int32_t value(int k) { return (int32_t)((int64_t)bet * mult_centi(k) / 100); }

static void cash(void) {
  won = value(level);
  state = WON;
  pay(won, bet);
  coins(20);
}

static void update(void) {
  if (state != PLAY) {
    stake_keys(true);
    if (hit_ok() && (bet = take_bet())) {
      for (int i = 0; i < FLOORS; i++) trap[i] = rnd(3), chosen[i] = -1;
      level = 0;
      state = PLAY;
    }
    return;
  }
  if (hit(eadk_key_left)) cur = (cur + 2) % 3;
  if (hit(eadk_key_right)) cur = (cur + 1) % 3;
  if (hit(eadk_key_ok)) {
    int x = 66 + cur * 66, y = 192 - level * 22;
    chosen[level] = cur;
    if (cur == trap[level]) {
      state = LOST;
      burst(x, y, 45, ORANGE, 50);
      burst(x, y, 20, RED, 30);
      shake(18);
    } else {
      burst(x, y, 16, GOLD, 32);
      if (++level == FLOORS) cash();
    }
  } else if (hit(eadk_key_exe)) {
    if (level) cash();
    else toast("Monte d'abord un étage (OK)");
  }
}

static void draw(void) {
  char buf[16];
  table_bg(RGB(45, 35, 100), RGB(8, 6, 25));
  for (int f = 0; f < FLOORS; f++) {
    int y = 192 - f * 22;
    if (!gfx_visible(y - 14, 28)) continue;
    bool here = state == PLAY && f == level;
    for (int k = 0; k < 3; k++) {
      int x = 66 + k * 66;
      bool reveal = state != BET && (chosen[f] >= 0 || state != PLAY);
      uint16_t c = here ? RGB(130, 100, 230) : RGB(65, 55, 120);
      if (reveal && k == trap[f]) c = RGB(190, 30, 50);
      else if (reveal && k == chosen[f]) c = RGB(30, 160, 90);
      if (here && k == cur) {
        glow(x, y, 36, GOLD, 150);
        rrect(x - 33, y - 12, 66, 23, 8, (ticks / 5) & 1 ? WHITE : GOLD);
      }
      rrect_grad(x - 30, y - 9, 60, 18, 6, mix(c, WHITE, 60), mix(c, BLACK, 90));
      if (reveal && k == trap[f]) {
        disc(x, y, 6, BLACK);
        disc(x - 2, y - 2, 2, GREY);
      } else if (reveal && k == chosen[f]) {
        triangle(x - 8, y - 2, x, y + 7, x + 8, y - 2, CYAN);
        triangle(x - 8, y - 2, x - 4, y - 7, x + 8, y - 2, WHITE);
        triangle(x - 4, y - 7, x + 4, y - 7, x + 8, y - 2, WHITE);
      }
    }
    s_mult(buf, mult_centi(f + 1));
    text(232, y - 7, buf, &font_small, f < level ? GREEN : (here ? GOLD : GREY));
  }
  if (state == LOST) text_sh(286, 90, "BOUM !", &font_big, RED);
  if (state == WON) { s_int(s_str(buf, "+"), won); text_gold(286, 90, buf, &font_big); }
  if (state == PLAY) {
    s_int(buf, level ? value(level) : 0);
    text_c(292, 150, "Gain", &font_small, GREY);
    text_c(292, 165, buf, &font_small, GOLD);
    button(262, 202, 108, "EXE:PRENDRE", GREEN, level > 0);
    hints("< > : case  OK : monter  EXE : prendre");
  } else {
    stake_badge(218, 202);
    button(100, 204, 130, "OK : GRIMPER", PURPLE, true);
    hints("OK : jouer  haut/bas : mise  Retour");
  }
}
static bool leave(void) { return state != PLAY; }
const game_t game_tower = {"La tour", RGB(100, 80, 200), enter, update, draw, leave};
