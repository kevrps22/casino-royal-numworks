/* Roulette européenne (un seul zéro). */
#include "casino.h"

static const uint8_t WHEEL[37] = {0,  32, 15, 19, 4,  21, 2,  25, 17, 34, 6,  27, 13,
                                  36, 11, 30, 8,  23, 10, 5,  24, 16, 33, 1,  20, 14,
                                  31, 9,  22, 18, 29, 7,  28, 12, 35, 3,  26};
/* Cases : 0..36 numéros, 37..39 douzaines, 40..45 chances simples. */
#define NCELL 46
enum { BET, SPIN, RESULT };
static int state, t, cur_row, cur_col, result, index_win;
static int32_t bets[NCELL], total, won;
static int history[9], nhist;
#define SPIN_T 150

static bool is_red(int n) {
  static const uint64_t reds = (1ULL << 1) | (1ULL << 3) | (1ULL << 5) | (1ULL << 7) | (1ULL << 9) |
      (1ULL << 12) | (1ULL << 14) | (1ULL << 16) | (1ULL << 18) | (1ULL << 19) | (1ULL << 21) |
      (1ULL << 23) | (1ULL << 25) | (1ULL << 27) | (1ULL << 30) | (1ULL << 32) | (1ULL << 34) | (1ULL << 36);
  return (reds >> n) & 1;
}
static uint16_t num_color(int n) { return n == 0 ? RGB(20, 150, 80) : (is_red(n) ? RGB(200, 30, 50) : RGB(25, 25, 32)); }

/* Multiplicateur (mise comprise) de la case c si n sort. */
static int payout(int c, int n) {
  if (c <= 36) return c == n ? 36 : 0;
  if (!n) return 0;
  if (c <= 39) return (n - 1) / 12 == c - 37 ? 3 : 0;
  bool w = false;
  switch (c - 40) {
    case 0: w = n <= 18; break;
    case 1: w = n % 2 == 0; break;
    case 2: w = is_red(n); break;
    case 3: w = !is_red(n); break;
    case 4: w = n % 2 == 1; break;
    default: w = n >= 19; break;
  }
  return w ? 2 : 0;
}

static int cursor_cell(void) {
  if (cur_row < 3) return cur_col == 0 ? 0 : (cur_col - 1) * 3 + 3 - cur_row;
  return cur_row == 3 ? 37 + cur_col : 40 + cur_col;
}

static void clear_bets(void) {
  for (int i = 0; i < NCELL; i++) bets[i] = 0;
  total = 0;
}
static void enter(void) { state = BET; cur_row = 4; cur_col = 2; clear_bets(); }

static void move(void) {
  if (hit(eadk_key_up) && cur_row > 0) {
    if (cur_row == 4) cur_col /= 2;
    else if (cur_row == 3) cur_col = 2 + cur_col * 4;
    cur_row--;
  } else if (hit(eadk_key_down) && cur_row < 4) {
    cur_row++;
    if (cur_row == 3) cur_col = cur_col ? (cur_col - 1) / 4 : 0;
    else if (cur_row == 4) cur_col *= 2;
  }
  int n = cur_row < 3 ? 13 : (cur_row == 3 ? 3 : 6);
  if (hit(eadk_key_left)) cur_col = (cur_col + n - 1) % n;
  if (hit(eadk_key_right)) cur_col = (cur_col + 1) % n;
}

/* Angle de la roue et de la bille à l'image t de la rotation. */
static void spin_angles(int time, int *wheel, int *ball, int *radius) {
  int left = SPIN_T - time;
  if (left < 0) left = 0;
  int e = left * left / 22; /* décélération */
  *wheel = (int)((time * 5) & 1023);
  int pocket = *wheel + index_win * 1024 / 37 + 14;
  *ball = pocket - e * 4 - left * 3;
  *radius = time < 90 ? 86 : (time < 125 ? 86 - (time - 90) * 22 / 35 : 64);
  if (time > 105 && time < 135) *radius += (isin(time * 90) * (135 - time)) / 6000;
}

static void update(void) {
  if (state == BET) {
    stake_keys(false);
    move();
    if (hit(eadk_key_ok)) {
      int32_t a = stake();
      if (a <= 0) toast("Plus de jetons !");
      else if (take_amount(a)) {
        bets[cursor_cell()] += a;
        total += a;
      }
    }
    if (hit(eadk_key_backspace) && total) {
      balance += total;
      shown_balance = balance;
      clear_bets();
    }
    if (hit(eadk_key_exe)) {
      if (!total) toast("Pose une mise avec OK");
      else {
        result = rnd(37);
        for (int i = 0; i < 37; i++)
          if (WHEEL[i] == result) index_win = i;
        state = SPIN;
        t = 0;
      }
    }
    return;
  }
  if (state == SPIN) {
    t++;
    if (hit_ok() && t < SPIN_T - 40) t = SPIN_T - 40;
    if (t >= SPIN_T + 25) {
      state = RESULT;
      won = 0;
      for (int i = 0; i < NCELL; i++) won += bets[i] * payout(i, result);
      pay(won, total);
      for (int i = 8; i > 0; i--) history[i] = history[i - 1];
      history[0] = result;
      if (nhist < 9) nhist++;
    }
    return;
  }
  if (hit_ok()) {
    state = BET;
    clear_bets();
  }
}

static void bet_chip(int x, int y, int32_t v) {
  char buf[12];
  if (v >= 1000) s_str(s_int(buf, v / 1000), "k");
  else s_int(buf, v);
  int w = text_w(buf, &font_small) + 4;
  if (w < 13) w = 13;
  rrect(x - w / 2 - 1, y - 8, w + 2, 15, 7, WHITE);
  rrect(x - w / 2, y - 7, w, 13, 6, GOLD);
  text_c(x, y - 7, buf, &font_small, BLACK);
}

static void cell_rect(int row, int col, int *x, int *y, int *w, int *h) {
  *h = 26;
  *y = 46 + row * 27;
  if (row < 3) { *x = 4 + col * 24; *w = 23; if (!col) { *y = 46; *h = 80; } }
  else if (row == 3) { *x = 28 + col * 96; *w = 95; }
  else { *x = 28 + col * 48; *w = 47; }
}

static void draw_table(void) {
  static const char *const DOZ[3] = {"1 - 12", "13 - 24", "25 - 36"};
  static const char *const OUT[6] = {"1-18", "PAIR", "", "", "IMPAIR", "19-36"};
  char buf[24];
  table_bg(RGB(20, 120, 70), RGB(5, 45, 30));
  for (int i = 0; i < nhist; i++) {
    disc(92 + i * 23, 33, 9, num_color(history[i]));
    s_int(buf, history[i]);
    text_c(92 + i * 23, 27, buf, &font_small, WHITE);
  }
  text(8, 27, "Derniers", &font_small, GOLD);
  int sel = cursor_cell();
  for (int row = 0; row < 5; row++) {
    int n = row < 3 ? 13 : (row == 3 ? 3 : 6);
    for (int col = 0; col < n; col++) {
      int x, y, w, h;
      int c = row < 3 ? (col == 0 ? 0 : (col - 1) * 3 + 3 - row) : (row == 3 ? 37 + col : 40 + col);
      if (row < 3 && !col && row) continue; /* le zéro couvre trois lignes */
      cell_rect(row, col, &x, &y, &w, &h);
      if (!gfx_visible(y - 4, h + 8)) continue;
      uint16_t fill = RGB(15, 90, 55);
      if (c <= 36) fill = num_color(c);
      if (c == 42) fill = RGB(200, 30, 50);
      if (c == 43) fill = RGB(25, 25, 32);
      bool win = state == RESULT && payout(c, result) && ((ticks / 5) & 1);
      if (win) fill = GOLD;
      rect(x, y, w, h, GOLD_D);
      rect(x + 1, y + 1, w - 2, h - 2, fill);
      if (c <= 36) {
        { s_int(buf, c); text_c(x + w / 2 + 1, y + h / 2 - 7, buf, &font_small, win ? BLACK : WHITE); }
      } else if (c <= 39) text_c(x + w / 2, y + 6, DOZ[col], &font_small, WHITE);
      else if (c == 42 || c == 43) {
        suit(x + w / 2 - 12, y + 7, c == 42 ? 2 : 0, false, WHITE);
        suit(x + w / 2 + 1, y + 7, c == 42 ? 1 : 3, false, WHITE);
      } else text_c(x + w / 2, y + 6, OUT[col], &font_small, WHITE);
      if (bets[c]) bet_chip(w > 30 ? x + w - 11 : x + w / 2, y + h - 8, bets[c]);
    }
  }
  if (state == BET) {
    int x, y, w, h;
    cell_rect(cur_row, cur_col, &x, &y, &w, &h);
    uint16_t col = (ticks / 6) & 1 ? WHITE : GOLD;
    rect(x - 2, y - 2, w + 4, 3, col);
    rect(x - 2, y + h - 1, w + 4, 3, col);
    rect(x - 2, y - 2, 3, h + 4, col);
    rect(x + w - 1, y - 2, 3, h + 4, col);
    stake_badge(6, 186);
    char *p = s_str(buf, "Sur la table ");
    s_int(p, total);
    text(112, 190, buf, &font_small, WHITE);
    text(112, 208, sel <= 36 ? "Plein : x36" : (sel <= 39 ? "Douzaine : x3" : "Chance simple : x2"),
         &font_small, GOLD);
    hints("OK:jeton EXE:lancer +/-:mise Suppr:vider");
  } else {
    disc(40, 200, 19, GOLD);
    disc(40, 200, 17, num_color(result));
    s_int(buf, result);
    text_c(40, 190, buf, &font_big, WHITE);
    if (won) {
      s_int(s_str(buf, "Tu reçois "), won);
      text_sh(180, 190, buf, &font_big, GOLD);
    } else text_sh(180, 190, "Perdu !", &font_big, RED);
    hints("OK : nouvelles mises  Retour : menu");
  }
}

static void draw_wheel(void) {
  const int cx = 160, cy = 124, R = 96;
  int wa, ba, br;
  char buf[8];
  spin_angles(t, &wa, &ba, &br);
  table_bg(RGB(20, 120, 70), RGB(5, 45, 30));
  glow(cx, cy, 130, GOLD, 70);
  disc(cx, cy, R + 4, GOLD_D);
  disc(cx, cy, R + 2, GOLD);
  /* couronne : couleur calculée pour chaque pixel à partir de son angle */
  for (int j = -R; j <= R; j++) {
    if (!gfx_visible(cy + j, 1)) continue;
    for (int i = -R; i <= R; i++) {
      int d = i * i + j * j;
      if (d > R * R) continue;
      uint16_t c;
      if (d > 74 * 74 || (d <= 70 * 70 && d > 54 * 54)) {
        int a = (iatan2(j, i) - wa + 14) & 1023;
        c = num_color(WHEEL[a * 37 / 1024]);
        if (d <= 70 * 70) c = mix(c, BLACK, 90);
        if ((a * 37) % 1024 < 70) c = GOLD;
      } else if (d > 70 * 70) c = GOLD;
      else if (d > 50 * 50) c = GOLD_D;
      else c = mix(RGB(120, 60, 20), RGB(50, 22, 8), d * 256 / (50 * 50));
      pixel(cx + i, cy + j, c);
    }
  }
  for (int k = 0; k < 37; k++) {
    int a = wa + k * 1024 / 37 + 1024 / 74 - 14;
    int x = cx + icos(a) * 85 / 1024, y = cy + isin(a) * 85 / 1024;
    if (!(k & 1)) {
      s_int(buf, WHEEL[k]);
      text_c(x, y - 6, buf, &font_small, WHITE);
    }
  }
  for (int k = 0; k < 4; k++) {
    int a = wa + k * 256;
    int x = cx + icos(a) * 30 / 1024, y = cy + isin(a) * 30 / 1024;
    line(cx, cy, x, y, GOLD, 4);
    disc(x, y, 5, GOLD);
  }
  disc(cx, cy, 11, GOLD);
  disc(cx - 3, cy - 3, 3, WHITE);
  int bx = cx + icos(ba) * br / 1024, by = cy + isin(ba) * br / 1024;
  glow(bx, by, 11, WHITE, 150);
  disc(bx, by, 4, WHITE);
  if (t >= SPIN_T) {
    disc(cx, cy, 24, GOLD);
    disc(cx, cy, 21, num_color(result));
    s_int(buf, result);
    text_c(cx, cy - 10, buf, &font_big, WHITE);
  }
  hints("OK : accélérer");
}

static void draw(void) {
  if (state == SPIN) draw_wheel();
  else draw_table();
}

static bool leave(void) {
  if (state == SPIN) return false;
  if (state == BET && total) {
    balance += total;
    shown_balance = balance;
    clear_bets();
  }
  return true;
}
const game_t game_roulette = {"Roulette", RGB(30, 150, 80), enter, update, draw, leave};
