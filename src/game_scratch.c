/* Ticket à gratter : trois symboles identiques. Retour théorique 97 %. */
#include "casino.h"

static const int PRIZE[6] = {1, 2, 5, 10, 50, 200}; /* par symbole */
static const int CHANCE[6] = {18000, 12000, 5000, 1500, 200, 25}; /* sur 100000 */
static int state, cur, win_sym, sym[9], opened[9];
static int32_t bet, won;

static void enter(void) { state = 0; cur = 4; }

static void deal(void) {
  int r = rnd(100000), count[6] = {0};
  win_sym = -1;
  for (int s = 0; s < 6; s++) {
    if (r < CHANCE[s]) { win_sym = s; break; }
    r -= CHANCE[s];
  }
  for (int i = 0; i < 9; i++) sym[i] = -1, opened[i] = 0;
  for (int k = 0; win_sym >= 0 && k < 3;) {
    int i = rnd(9);
    if (sym[i] < 0) { sym[i] = win_sym; k++; }
  }
  for (int i = 0; i < 9; i++) {
    if (sym[i] >= 0) continue;
    int s;
    do s = rnd(6); while (s == win_sym || count[s] >= 2);
    count[s]++;
    sym[i] = s;
  }
}

static void center(int i, int *x, int *y) { *x = 48 + (i % 3) * 56; *y = 60 + (i / 3) * 54; }

static void scratch(int i) {
  if (opened[i]) return;
  int x, y;
  center(i, &x, &y);
  opened[i] = (int)ticks;
  burst(x, y, 18, RGB(190, 190, 200), 30);
}

static void update(void) {
  if (state != 1) {
    stake_keys(true);
    if (hit_ok() && (bet = take_bet())) { deal(); state = 1; }
    return;
  }
  if (hit(eadk_key_left)) cur = cur % 3 ? cur - 1 : cur + 2;
  if (hit(eadk_key_right)) cur = cur % 3 == 2 ? cur - 2 : cur + 1;
  if (hit(eadk_key_up)) cur = (cur + 6) % 9;
  if (hit(eadk_key_down)) cur = (cur + 3) % 9;
  if (hit(eadk_key_ok)) scratch(cur);
  if (hit(eadk_key_exe))
    for (int i = 0; i < 9; i++) scratch(i);
  for (int i = 0; i < 9; i++)
    if (!opened[i]) return;
  state = 2;
  won = win_sym >= 0 ? bet * PRIZE[win_sym] : 0;
  pay(won, bet);
}

static void draw(void) {
  char buf[16];
  table_bg(RGB(150, 100, 10), RGB(45, 20, 4));
  frame(14, 28, 180, 172, 12, GOLD, RGB(120, 15, 45));
  for (int i = 0; i < 9; i++) {
    int x, y;
    center(i, &x, &y);
    if (!gfx_visible(y - 30, 60)) continue;
    if (state == 1 && i == cur) rrect(x - 28, y - 27, 56, 54, 9, (ticks / 5) & 1 ? WHITE : GOLD);
    bool open = state && opened[i];
    rrect(x - 25, y - 24, 50, 48, 7, open ? WHITE : GREY);
    if (open) {
      if (state == 2 && sym[i] == win_sym) rrect(x - 25, y - 24, 50, 48, 7, (ticks / 4) & 1 ? GOLD : WHITE);
      slot_symbol(sym[i], x, y);
    } else {
      rrect_grad(x - 25, y - 24, 50, 48, 7, RGB(220, 222, 232), RGB(110, 112, 130));
      for (int k = 0; k < 4; k++) line(x - 18 + k * 10, y + 16, x - 8 + k * 10, y - 16, RGB(195, 198, 210), 2);
      text_c(x, y - 9, "?", &font_big, RGB(80, 80, 100));
    }
  }
  frame(202, 28, 114, 172, 10, GOLD_D, DARK);
  text_c(259, 33, "3 pareils", &font_small, WHITE);
  for (int s = 0; s < 6; s++) {
    static const char *const N[6] = {"Cerise", "Citron", "Cloche", "Étoile", "Diamant", "Sept"};
    int y = 54 + s * 23;
    if (state == 2 && s == win_sym) rrect(206, y - 3, 106, 20, 5, RED);
    text(210, y, N[s], &font_small, WHITE);
    char *p = s_str(buf, "x");
    s_int(p, PRIZE[s]);
    text(308 - text_w(buf, &font_small), y, buf, &font_small, GOLD);
  }
  stake_badge(4, 202);
  if (state == 1) {
    button(200, 202, 150, "EXE : TOUT GRATTER", PURPLE, false);
    hints("flèches + OK : gratter  EXE : tout");
  } else {
    if (state == 2) {
      if (won) { s_int(s_str(buf, "+"), won); text_gold(150, 203, buf, &font_big); }
      else text_sh(150, 203, "Perdu", &font_big, GREY);
    }
    button(258, 202, 112, "OK : TICKET", GREEN, true);
    hints("OK : acheter  haut/bas : mise");
  }
}
static bool leave(void) { return state != 1; }
const game_t game_scratch = {"Grattage", RGB(200, 130, 20), enter, update, draw, leave};
