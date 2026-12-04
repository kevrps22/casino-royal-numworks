/* Mines : chaque diamant augmente le multiplicateur, une bombe fait tout perdre. */
#include "casino.h"

enum { BET, PLAY, LOST, WON };
static int state, nmines = 3, cur, found, opened_t[25];
static uint32_t mines, open;
static int32_t bet, won;

static void enter(void) { state = BET; open = mines = 0; found = 0; cur = 12; }

static float mult_for(int k) {
  float m = 0.97f;
  for (int i = 0; i < k; i++) m *= (float)(25 - i) / (float)(25 - nmines - i);
  return m;
}
static int32_t value(int k) {
  float v = (float)bet * mult_for(k);
  return v > 99999999.0f ? 99999999 : (int32_t)v;
}
static void cell_center(int i, int *x, int *y) { *x = 30 + (i % 5) * 39; *y = 46 + (i / 5) * 37; }

static void cash(void) {
  won = value(found);
  state = WON;
  pay(won, bet);
  coins(16);
}

static void update(void) {
  if (state == BET || state == LOST || state == WON) {
    stake_keys(true);
    if (hit(eadk_key_left) && nmines > 1) nmines--;
    if (hit(eadk_key_right) && nmines < 20) nmines++;
    if (hit_ok() && (bet = take_bet())) {
      mines = open = 0;
      found = 0;
      for (int n = 0; n < nmines;) {
        int i = rnd(25);
        if (!((mines >> i) & 1)) { mines |= 1u << i; n++; }
      }
      state = PLAY;
    }
    return;
  }
  if (hit(eadk_key_left)) cur = cur % 5 ? cur - 1 : cur + 4;
  if (hit(eadk_key_right)) cur = cur % 5 == 4 ? cur - 4 : cur + 1;
  if (hit(eadk_key_up)) cur = (cur + 20) % 25;
  if (hit(eadk_key_down)) cur = (cur + 5) % 25;
  if (hit(eadk_key_ok) && !((open >> cur) & 1)) {
    int x, y;
    cell_center(cur, &x, &y);
    open |= 1u << cur;
    opened_t[cur] = (int)ticks;
    if ((mines >> cur) & 1) {
      state = LOST;
      burst(x, y, 45, ORANGE, 52);
      burst(x, y, 25, RED, 30);
      shake(18);
    } else {
      found++;
      burst(x, y, 12, CYAN, 26);
      if (found == 25 - nmines) cash();
    }
  } else if (hit(eadk_key_exe)) {
    if (found) cash();
    else toast("Ouvre au moins une case (OK)");
  }
}

static void draw(void) {
  char buf[32];
  table_bg(RGB(30, 40, 90), DARK);
  for (int i = 0; i < 25; i++) {
    int x, y;
    cell_center(i, &x, &y);
    if (!gfx_visible(y - 22, 44)) continue;
    bool o = (open >> i) & 1, m = (mines >> i) & 1;
    bool reveal = o || state == LOST || state == WON;
    if (state == PLAY && i == cur) rrect(x - 20, y - 19, 40, 38, 9, (ticks / 5) & 1 ? WHITE : GOLD);
    if (!reveal) {
      rrect_grad(x - 17, y - 16, 35, 33, 7, RGB(110, 130, 220), RGB(50, 60, 130));
      rect_a(x - 13, y - 13, 27, 3, WHITE, 70);
      continue;
    }
    rrect(x - 17, y - 16, 35, 33, 7, o && m ? RED : RGB(25, 25, 50));
    int grow = o ? (int)ticks - opened_t[i] : 99;
    int s = grow < 6 ? 4 + grow * 2 : 14;
    if (m) {
      if (!o) s = 9;
      disc(x, y + 1, s * 3 / 4, BLACK);
      disc(x - s / 4, y - s / 4, s / 5, GREY);
      line(x + s / 3, y - s / 2, x + s * 2 / 3, y - s * 5 / 6, GOLD, 2);
    } else {
      if (!o) s = 7;
      else glow(x, y, 17, CYAN, 90);
      triangle(x - s, y - s / 3, x, y + s, x + s, y - s / 3, o ? CYAN : RGB(60, 100, 130));
      triangle(x - s, y - s / 3, x - s / 2, y - s * 3 / 4, x + s, y - s / 3, o ? RGB(180, 245, 255) : RGB(80, 120, 150));
      triangle(x - s / 2, y - s * 3 / 4, x + s / 2, y - s * 3 / 4, x + s, y - s / 3, o ? RGB(180, 245, 255) : RGB(80, 120, 150));
    }
  }
  frame(208, 28, 108, 168, 12, GOLD_D, DARK);
  s_int(buf, nmines);
  text_c(262, 34, "Mines", &font_small, GREY);
  text_c(262, 47, buf, &font_big, RED);
  if (state == BET) {
    text_c(262, 68, "< >", &font_small, WHITE);
    text_c(262, 92, "1er gain", &font_small, GREY);
    s_mult(buf, (int)(mult_for(1) * 100.0f));
    text_c(262, 106, buf, &font_big, GREEN);
  } else {
    text_c(262, 72, "Multiplicateur", &font_small, GREY);
    s_mult(buf, (int)(mult_for(found) * 100.0f));
    text_c(262, 85, found ? buf : "-", &font_big, GREEN);
    text_c(262, 110, "Gain", &font_small, GREY);
    s_int(buf, state == LOST ? 0 : (state == WON ? won : (found ? value(found) : 0)));
    text_c(262, 123, buf, &font_big, GOLD);
    if (state == PLAY && found < 25 - nmines) {
      text_c(262, 148, "Suivant", &font_small, GREY);
      s_mult(buf, (int)(mult_for(found + 1) * 100.0f));
      text_c(262, 161, buf, &font_small, WHITE);
    }
    if (state == LOST) text_c(262, 156, "BOUM !", &font_big, RED);
  }
  if (state == PLAY) {
    button(262, 200, 106, "EXE:PRENDRE", GREEN, found > 0);
    hints("flèches + OK : ouvrir  EXE : encaisser");
  } else {
    stake_badge(214, 200);
    hints("OK:jouer < >:mines haut/bas:mise");
  }
}

static bool leave(void) { return state != PLAY; }
const game_t game_mines = {"Mines", RGB(70, 90, 210), enter, update, draw, leave};
