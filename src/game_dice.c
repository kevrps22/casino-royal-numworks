/* Sous / pile / sur 7 avec deux dés. */
#include "casino.h"

static const char *const NAME[3] = {"MOINS DE 7", "PILE 7", "PLUS DE 7"};
static const int MULT[3] = {233, 580, 233}; /* centièmes */
static int choice, state, t, d1, d2, rolled;
static int32_t bet, won;

static void enter(void) { state = 0; choice = 0; d1 = 3; d2 = 4; rolled = 0; }

static void update(void) {
  if (!state) {
    stake_keys(true);
    if (hit(eadk_key_left)) choice = (choice + 2) % 3;
    if (hit(eadk_key_right)) choice = (choice + 1) % 3;
    if (hit_ok() && (bet = take_bet())) { state = 1; t = 0; rolled = 0; }
    return;
  }
  t++;
  if (t < 40) {
    if (t % 3 == 0) { d1 = 1 + rnd(6); d2 = 1 + rnd(6); }
  } else if (t == 40) {
    d1 = 1 + rnd(6);
    d2 = 1 + rnd(6);
    shake(6);
    burst(112, 128, 12, WHITE, 30);
    burst(208, 128, 12, WHITE, 30);
  } else if (t == 52) {
    int s = d1 + d2;
    bool ok = choice == 0 ? s < 7 : (choice == 1 ? s == 7 : s > 7);
    won = ok ? (int32_t)((int64_t)bet * MULT[choice] / 100) : 0;
    state = 0;
    rolled = 1;
    pay(won, bet);
  }
}

static void die(int x, int y, int v, uint16_t face, uint16_t dot) {
  static const uint16_t PIPS[7] = {0, 0x010, 0x101, 0x111, 0x145, 0x155, 0x16D};
  rect_a(x - 26, y + 34, 60, 6, BLACK, 90);
  rrect(x - 28, y - 28, 60, 60, 13, mix(face, BLACK, 120)); /* tranche */
  rrect_grad(x - 30, y - 30, 58, 58, 12, mix(face, WHITE, 90), face);
  for (int i = 0; i < 9; i++)
    if ((PIPS[v] >> i) & 1) {
      int px = x - 17 + (i % 3) * 16, py = y - 17 + (i / 3) * 16;
      disc(px, py, 5, mix(face, BLACK, 90));
      disc(px, py + 1, 4, dot);
    }
}

static void draw(void) {
  char buf[24];
  table_bg(RGB(140, 25, 40), RGB(40, 4, 14));
  int hop = state && t < 40 ? isin(t * 90) : 0;
  if (hop < 0) hop = -hop;
  hop = hop * (40 - (t < 40 ? t : 40)) / 1024;
  int wob = state && t < 40 ? isin(t * 150) * 8 / 1024 : 0;
  die(112 + wob, 96 - hop, d1, RGB(235, 235, 240), BLACK);
  die(208 - wob, 96 - hop / 2, d2, RGB(215, 30, 55), WHITE);
  if (rolled && !state) {
    s_int(s_str(buf, "Total "), d1 + d2);
    text_sh(160, 34, buf, &font_big, WHITE);
    if (won) { s_int(s_str(buf, "+"), won); text_gold(160, 134, buf, &font_big); }
    else text_sh(160, 134, "Perdu !", &font_big, GREY);
  } else text_gold(160, 34, state ? "..." : "FAITES VOS JEUX", &font_big);
  for (int i = 0; i < 3; i++) {
    int x = 56 + i * 104;
    button(x, 162, 98, NAME[i], i == 1 ? PURPLE : (i ? ORANGE : BLUE), i == choice);
    s_mult(buf, MULT[i]);
    text_sh(x, 187, buf, &font_small, i == choice ? GOLD : WHITE);
  }
  stake_badge(112, 203);
  hints("< > : pari  OK : lancer  haut/bas : mise");
}
static bool leave(void) { return !state; }
const game_t game_dice = {"Dés : le 7", RGB(190, 40, 55), enter, update, draw, leave};
