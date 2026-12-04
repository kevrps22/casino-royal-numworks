/* Pile ou face, quitte ou double (x1,96 par coup gagné). */
#include "casino.h"

enum { BET, PLAY, FLIP, LOST, WON };
static int state, side, shown, t, streak, back;
static int32_t bet, pot;

static void enter(void) { state = BET; side = 0; shown = 0; streak = 0; }

static void flip(void) { back = state; state = FLIP; t = 0; }

static void update(void) {
  if (state == FLIP) {
    t++;
    if (t == 36) {
      shown = rnd(2);
      burst(160, 122, 10, GOLD, 28);
      if (shown == side) {
        int64_t v = (int64_t)pot * 196 / 100;
        pot = v > 99999999 ? 99999999 : (int32_t)v;
        streak++;
        state = PLAY;
        burst(160, 100, 20 + streak * 4, 0, 44);
      } else {
        pot = 0;
        state = LOST;
        shake(12);
      }
    }
    return;
  }
  if (hit(eadk_key_left) || hit(eadk_key_right)) side = !side;
  if (state != PLAY) stake_keys(true);
  if (state == PLAY && hit(eadk_key_exe)) {
    state = WON;
    pay(pot, bet);
    coins(20);
  } else if (state == PLAY ? hit(eadk_key_ok) : hit_ok()) {
    if (state != PLAY) {
      if (!(bet = take_bet())) return;
      pot = bet;
      streak = 0;
    }
    flip();
  }
}

static void draw(void) {
  char buf[24];
  table_bg(RGB(30, 60, 130), DARK);
  int w = 46, y = 108, face = shown;
  if (state == FLIP) {
    int c = icos(t * 128);
    face = ((t * 128 + 256) / 512) & 1;
    w = (c < 0 ? -c : c) * 46 / 1024;
    y -= isin(t * 512 / 36) * 28 / 1024;
  }
  glow(160, 108, 80, GOLD, state == PLAY ? 140 : 60);
  rect_a(160 - 30, 160, 60, 5, BLACK, 90);
  if (w < 3) w = 3;
  /* pièce vue de côté : empilement de tranches horizontales */
  for (int j = -46; j <= 46; j++) {
    int half = 0;
    while ((half + 1) * (half + 1) + j * j <= 46 * 46) half++;
    int h = half * w / 46;
    rect(160 - h - 3, y + j, 2 * h + 7, 1, GOLD_D);
    rect(160 - h, y + j, 2 * h + 1, 1, mix(RGB(255, 235, 130), RGB(220, 150, 20), (j + 46) * 256 / 92));
  }
  if (w > 30) {
    for (int k = 0; k < 20; k++) {
      int a = k * 1024 / 20;
      disc(160 + icos(a) * (w - 7) / 1024, y + isin(a) * 39 / 1024, 1, GOLD_D);
    }
    text_c(160, y - 20, face ? "F" : "P", &font_huge, RGB(130, 80, 5));
    text_c(160, y + 17, face ? "FACE" : "PILE", &font_small, RGB(130, 80, 5));
  }
  if (state == LOST) text_sh(160, 32, "PERDU !", &font_big, RED);
  else if (state == WON) text_gold(160, 32, "ENCAISSÉ !", &font_big);
  else text_gold(160, 32, "PILE OU FACE", &font_big);
  button(52, 170, 90, "PILE", BLUE, side == 0);
  button(268, 170, 90, "FACE", PURPLE, side == 1);
  if (state != BET) {
    s_int(s_str(buf, "Série "), streak);
    text_sh(160, 168, buf, &font_small, WHITE);
    s_int(buf, pot);
    text_gold(160, 182, buf, &font_big);
  }
  if (state == PLAY || (state == FLIP && back == PLAY)) {
    button(160, 202, 150, "EXE : ENCAISSER", GREEN, state == PLAY);
    hints("OK : doubler  EXE : prendre  < > : face");
  } else {
    stake_badge(112, 203);
    hints("< > : choisir  OK : lancer  haut/bas");
  }
}
static bool leave(void) { return state == BET || state == LOST || state == WON; }
const game_t game_coin = {"Pile ou face", RGB(200, 150, 30), enter, update, draw, leave};
