/* Plus haut ou plus bas (sabot infini). */
#include "casino.h"

enum { BET, PLAY, LOST, WON };
static int state, card, prev, born, streak;
static int32_t bet, pot;

static int random_card(void) { return rnd(52); }
static void enter(void) { state = BET; card = random_card(); prev = -1; born = 0; streak = 0; }

/* Nombre de rangs gagnants sur 13. « Plus haut » inclut l'égalité sauf sur un 2
 * (strictement), « plus bas » aussi sauf sur un as. */
static int wins(int r, bool up) {
  if (up) return r == 0 ? 12 : 13 - r;
  return r == 12 ? 12 : r + 1;
}
static bool is_win(int r, int n, bool up) {
  if (up) return r == 0 ? n > r : n >= r;
  return r == 12 ? n < r : n <= r;
}
static int mult_centi(bool up) { return 97 * 13 / wins(card % 13, up); }

static void update(void) {
  if (state != PLAY) {
    stake_keys(true);
    if (hit_ok() && (bet = take_bet())) {
      card = random_card();
      prev = -1;
      born = (int)ticks;
      pot = bet;
      streak = 0;
      state = PLAY;
    }
    return;
  }
  if (hit(eadk_key_up) || hit(eadk_key_down)) {
    bool up = hit(eadk_key_up);
    int m = mult_centi(up);
    int n = random_card();
    bool ok = is_win(card % 13, n % 13, up);
    prev = card;
    card = n;
    born = (int)ticks;
    if (ok) {
      int64_t v = (int64_t)pot * m / 100;
      pot = v > 99999999 ? 99999999 : (int32_t)v;
      streak++;
      burst(160, 100, 14 + streak * 4, 0, 36);
    } else {
      pot = 0;
      state = LOST;
      shake(12);
    }
  } else if (hit_ok()) {
    if (!streak) toast("Devine d'abord (haut / bas)");
    else {
      state = WON;
      pay(pot, bet);
      coins(16);
    }
  }
}

static void draw(void) {
  char buf[32];
  table_bg(RGB(20, 110, 130), DARK);
  int age = (int)ticks - born;
  if (state == PLAY && streak) glow(160, 100, 56 + streak * 4, hue((int)ticks * 20), 130);
  else glow(160, 100, 58, WHITE, 50);
  if (prev >= 0) draw_card(66, 72, prev, false, CARD_W);
  if (age < 8) draw_card(140, 72, card, age < 4, CARD_W * (age < 4 ? 4 - age : age - 4) / 4);
  else draw_card(140, 72, card, state == BET, CARD_W);
  if (state == BET) {
    text_sh(160, 34, "PLUS OU MOINS", &font_big, GOLD);
    button(160, 170, 130, "OK : JOUER", GREEN, true);
    stake_badge(112, 200);
    hints("OK : jouer  haut/bas : mise  Retour");
    return;
  }
  s_int(s_str(buf, "Série : "), streak);
  text_sh(266, 30, buf, &font_small, WHITE);
  s_int(buf, pot);
  text(224, 82, "Cagnotte", &font_small, GREY);
  text(224, 96, buf, &font_big, pot ? GOLD : RED);
  if (state == PLAY) {
    for (int up = 1; up >= 0; up--) {
      int y = up ? 34 : 140;
      frame(100, y, 120, 30, 9, up ? GREEN : RED, DARK);
      if (up) triangle(108, y + 21, 117, y + 8, 126, y + 21, GREEN);
      else triangle(108, y + 9, 117, y + 22, 126, y + 9, RED);
      s_mult(buf, mult_centi(up));
      text(150, y + 5, buf, &font_big, WHITE);
    }
    button(160, 200, 150, "OK : ENCAISSER", PURPLE, streak > 0);
    hints("haut : plus  bas : moins  OK : prendre");
  } else {
    text_sh(160, 40, state == WON ? "ENCAISSÉ !" : "PERDU !", &font_big, state == WON ? GOLD : RED);
    button(160, 170, 130, "OK : REJOUER", BLUE, true);
    stake_badge(112, 200);
    hints("OK : rejouer  haut/bas : mise  Retour");
  }
}

static bool leave(void) { return state != PLAY; }
const game_t game_hilo = {"Plus ou moins", RGB(20, 150, 170), enter, update, draw, leave};
