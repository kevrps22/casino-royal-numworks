/* Keno : 1 à 6 numéros sur 40, 10 boules tirées. Retour ~95 %. */
#include "casino.h"

/* gains en dixièmes de la mise : PAY[numéros choisis][bons] */
static const uint16_t PAY[7][7] = {{0, 0, 0, 0, 0, 0, 0},       {0, 38, 0, 0, 0, 0, 0},
                                   {0, 10, 98, 0, 0, 0, 0},    {0, 0, 30, 440, 0, 0, 0},
                                   {0, 0, 15, 80, 1350, 0, 0}, {0, 0, 0, 50, 280, 7500, 0},
                                   {0, 0, 0, 30, 120, 750, 25000}};
static uint8_t picked[40], drawn[40], order[40];
static int state, cur, npick, t, hits;
static int32_t bet, won;

static void enter(void) {
  state = 0;
  cur = npick = 0;
  for (int i = 0; i < 40; i++) picked[i] = drawn[i] = 0;
}

static void update(void) {
  if (state == 1) {
    t++;
    if (t % 8 == 0 && t / 8 <= 10) {
      int n = order[t / 8 - 1];
      drawn[n] = 1;
      if (picked[n]) {
        hits++;
        burst(28 + (n % 8) * 29, 40 + (n / 8) * 31, 16, GOLD, 32);
      }
    }
    if (t >= 92) {
      state = 2;
      won = (int32_t)((int64_t)bet * PAY[npick][hits] / 10);
      pay(won, bet);
    }
    return;
  }
  stake_keys(false);
  if (hit(eadk_key_left)) cur = cur % 8 ? cur - 1 : cur + 7;
  if (hit(eadk_key_right)) cur = cur % 8 == 7 ? cur - 7 : cur + 1;
  if (hit(eadk_key_up)) cur = (cur + 32) % 40;
  if (hit(eadk_key_down)) cur = (cur + 8) % 40;
  if (hit(eadk_key_ok)) {
    if (state == 2) for (int i = 0; i < 40; i++) drawn[i] = 0;
    state = 0;
    if (picked[cur]) { picked[cur] = 0; npick--; }
    else if (npick < 6) { picked[cur] = 1; npick++; }
    else toast("6 numéros maximum");
  }
  if (hit(eadk_key_backspace)) enter();
  if (hit(eadk_key_exe)) {
    if (!npick) toast("Choisis un numéro avec OK");
    else if ((bet = take_bet())) {
      for (int i = 0; i < 40; i++) { order[i] = (uint8_t)i; drawn[i] = 0; }
      for (int i = 0; i < 10; i++) {
        int j = i + rnd(40 - i);
        uint8_t v = order[i];
        order[i] = order[j];
        order[j] = v;
      }
      state = 1;
      t = hits = 0;
    }
  }
}

static void draw(void) {
  char buf[16];
  table_bg(RGB(20, 70, 140), DARK);
  for (int i = 0; i < 40; i++) {
    int x = 28 + (i % 8) * 29, y = 42 + (i / 8) * 31;
    if (!gfx_visible(y - 18, 36)) continue;
    bool p = picked[i], d = drawn[i];
    if (state != 1 && i == cur) disc(x, y, 16, (ticks / 5) & 1 ? WHITE : GOLD);
    if (p && d) glow(x, y, 22, GOLD, 220);
    uint16_t c = p ? (d ? GOLD : PURPLE) : (d ? RED : RGB(40, 55, 110));
    disc(x, y, 13, mix(c, BLACK, 90));
    disc(x, y - 1, 12, c);
    disc(x - 4, y - 6, 3, mix(c, WHITE, 110));
    s_int(buf, i + 1);
    text_c(x, y - 7, buf, &font_small, p && d ? BLACK : WHITE);
  }
  frame(254, 28, 62, 166, 8, GOLD_D, DARK);
  text_c(285, 32, "Gains", &font_small, GREY);
  if (!npick) {
    text_c(285, 70, "Choisis", &font_small, WHITE);
    text_c(285, 84, "1 à 6", &font_small, WHITE);
    text_c(285, 98, "numéros", &font_small, WHITE);
  } else {
    int row = 0;
    for (int k = 1; k <= npick; k++) {
      if (!PAY[npick][k]) continue;
      int y = 50 + row++ * 28;
      bool on = state == 2 && hits == k;
      if (on) rrect(258, y - 2, 54, 27, 5, RED);
      char *s = s_int(buf, k);
      s_str(s, " bons");
      text_c(285, y, buf, &font_small, on ? WHITE : GREY);
      s = s_str(buf, "x");
      s = s_int(s, PAY[npick][k] / 10);
      if (PAY[npick][k] % 10) { s = s_str(s, "."); s_int(s, PAY[npick][k] % 10); }
      text_c(285, y + 12, buf, &font_small, GOLD);
    }
  }
  stake_badge(4, 200);
  if (state == 2) {
    if (won) { s_int(s_str(buf, "+"), won); text_gold(176, 200, buf, &font_big); }
    else text_sh(176, 200, "Perdu !", &font_big, GREY);
  } else button(196, 201, 150, "EXE : TIRAGE", GREEN, npick > 0 && state == 0);
  hints("OK:choisir EXE:tirer +/-:mise Suppr");
}
static bool leave(void) { return state != 1; }
const game_t game_keno = {"Keno", RGB(40, 100, 200), enter, update, draw, leave};
