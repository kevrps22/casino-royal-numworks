/* Funky Disco : roue de 32 cases façon jeu télévisé (inspiré de Funky Time),
 * avec trois bonus disco. Retour théorique entre 94 et 96 % selon le pari. */
#include "casino.h"

enum { ONE = 0, BAR = 10, DISCO = 11, VIP = 12 };
static const uint8_t SEG[32] = {0, 1, 0, BAR, 0, 2, 0, DISCO, 0, 3, 0, BAR, 0, 4, 0, VIP,
                                0, 5, 0, BAR, 0, 6, 0, DISCO, 0, 7, 0, BAR, 8, DISCO, 0, 9};
static const char LET[] = " FUNKYTIME";
static const char *const SPOT[5] = {"1", "LETTRE", "BAR", "DISCO", "VIP"};
static const char *const PAYS[5] = {"x2", "x3.4", "x3 à x19", "x4 à x22", "x12 à x66"};
static const uint8_t BAR_M[8] = {3, 4, 5, 5, 7, 8, 10, 19};    /* moyenne 7,6  (chance 4/32) */
static const uint8_t DISCO_M[8] = {4, 5, 6, 8, 10, 12, 15, 22}; /* moyenne 10,25 (3/32) ; VIP x3 (1/32) */
enum { BET, SPIN, BONUS, RESULT };
#define SPIN_T 140
#define BONUS_T 95
#define R 84
#define CX 100
#define CY 128
static int state, t, angle, from, delta, cur, kind, tiles[8], start_tile, hops;
static int32_t bets[5], total, won;

static int spot_of(int s) { return s == ONE ? 0 : (s <= 9 ? 1 : s - 8); }
static int under(void) { return ((768 - angle) & 1023) * 32 / 1024; }

static void clear_bets(void) {
  for (int i = 0; i < 5; i++) bets[i] = 0;
  total = 0;
}
static void enter(void) { state = BET; cur = 0; clear_bets(); }

static uint16_t seg_color(int k) {
  int s = SEG[k];
  if (s == ONE) return (k & 2) ? RGB(35, 45, 110) : RGB(55, 70, 150);
  if (s == BAR) return ORANGE;
  if (s == DISCO) return PURPLE;
  if (s == VIP) return GOLD;
  return hue(s * 85);
}

static void start_bonus(void) {
  const uint8_t *m = kind == BAR ? BAR_M : DISCO_M;
  for (int i = 0; i < 8; i++) tiles[i] = m[i] * (kind == VIP ? 3 : 1);
  for (int i = 7; i > 0; i--) { /* cases mélangées */
    int j = rnd(i + 1), v = tiles[i];
    tiles[i] = tiles[j];
    tiles[j] = v;
  }
  int chosen = rnd(8);
  start_tile = rnd(8);
  hops = 32 + ((chosen - start_tile) % 8 + 8) % 8;
  state = BONUS;
  t = 0;
  confetti(40);
}

static int lit_tile(void) {
  int p = t < BONUS_T ? t : BONUS_T;
  int k = hops - hops * (BONUS_T - p) * (BONUS_T - p) / (BONUS_T * BONUS_T);
  return (start_tile + k) % 8;
}

static void update(void) {
  if (state == BET || state == RESULT) {
    if (state == RESULT) { /* la roue reste sur la case gagnante */
      if (hit_ok()) { state = BET; clear_bets(); }
      return;
    }
    angle = (angle + 1) & 1023;
    stake_keys(false);
    if (hit(eadk_key_up)) cur = (cur + 4) % 5;
    if (hit(eadk_key_down)) cur = (cur + 1) % 5;
    if (hit(eadk_key_ok)) {
      int32_t a = stake();
      if (a <= 0) toast("Plus de jetons !");
      else if (take_amount(a)) { bets[cur] += a; total += a; }
    }
    if (hit(eadk_key_backspace) && total) {
      balance += total;
      shown_balance = balance;
      clear_bets();
    }
    if (hit(eadk_key_exe)) {
      if (!total) toast("Pose une mise avec OK");
      else {
        int seg = rnd(32);
        int target = 768 - (seg * 1024 + 512) / 32 + rnd(17) - 8;
        from = angle;
        delta = 5 * 1024 + ((target - from) & 1023);
        state = SPIN;
        t = 0;
      }
    }
    return;
  }
  t++;
  if (state == SPIN) {
    int before = under();
    float r = 1.0f - (float)t / SPIN_T;
    angle = (from + delta - (int)((float)delta * r * r * r)) & 1023;
    if (before != under() && t > SPIN_T / 2) burst(CX, CY - R - 4, 1, WHITE, 14);
    if (t < SPIN_T) return;
    kind = SEG[under()];
    int sp = spot_of(kind);
    if (kind >= BAR && bets[sp]) { start_bonus(); return; }
    won = 0;
    if (sp == 0) won = bets[0] * 2;
    else if (sp == 1) won = (int32_t)((int64_t)bets[1] * 34 / 10);
    state = RESULT;
    pay(won, total);
    return;
  }
  /* BONUS */
  if (t == BONUS_T) {
    int i = lit_tile();
    won = bets[spot_of(kind)] * tiles[i];
    burst(57 + (i < 4 ? i : 7 - i) * 69, i < 4 ? 128 : 182, 40, 0, 50);
    shake(8);
  }
  if (t >= BONUS_T + 30) {
    state = RESULT;
    pay(won, total);
  }
}

/* ---------------- dessin ---------------- */
static void disco_ball(int x, int y, int r) {
  for (int k = 0; k < 8; k++) { /* faisceaux tournants */
    int a = k * 128 + (int)ticks * 4;
    triangle_a(x, y, x + icos(a) * 260 / 1024, y + isin(a) * 260 / 1024,
               x + icos(a + 22) * 260 / 1024, y + isin(a + 22) * 260 / 1024, hue(k * 96 + (int)ticks * 6), 34);
  }
  line(x, 24, x, y - r, GREY, 1);
  glow(x, y, r + 14, WHITE, 70);
  disc(x, y, r, RGB(150, 150, 170));
  for (int j = -r; j < r; j += 4)
    for (int i = -r; i < r; i += 4) {
      if (i * i + j * j >= (r - 2) * (r - 2)) continue;
      int v = ((i / 4 + j / 4 + (int)ticks / 3) * 37) & 255;
      rect(x + i, y + j, 3, 3, mix(RGB(90, 90, 120), WHITE, v));
    }
  disc(x - r / 3, y - r / 3, r / 5, WHITE);
}

static void tile_text(char *buf, int m) { s_int(s_str(buf, "x"), m); }

static void draw_bonus(void) {
  static const char *const TITLE[3] = {"BONUS BAR", "BONUS DISCO", "VIP DISCO"};
  char buf[24];
  vgrad(-4, -4, SW + 8, SH + 8, RGB(40, 10, 70), RGB(8, 4, 24));
  disco_ball(160, 50, 20);
  text_gold(160, 78, TITLE[kind - BAR], &font_big);
  int lit = lit_tile();
  for (int i = 0; i < 8; i++) {
    int col = i < 4 ? i : 7 - i, row = i < 4 ? 0 : 1;
    int x = 24 + col * 69, y = 104 + row * 54;
    if (!gfx_visible(y - 10, 60)) continue;
    bool on = i == lit, done = t >= BONUS_T;
    uint16_t c = hue(i * 96 + (int)ticks * (done ? 0 : 8));
    if (on) {
      glow(x + 33, y + 23, 48, done ? GOLD : WHITE, 200);
      rrect(x - 3, y - 3, 72, 52, 10, (done && (ticks / 4) & 1) ? GOLD : WHITE);
    }
    rrect_grad(x, y, 66, 46, 8, mix(c, on ? WHITE : BLACK, on ? 120 : 110), mix(c, BLACK, 200));
    rect_a(x + 6, y + 3, 54, 8, WHITE, 40);
    tile_text(buf, tiles[i]);
    text_sh(x + 33, y + 13, buf, &font_big, on ? WHITE : RGB(220, 220, 235));
  }
  if (t >= BONUS_T) {
    s_int(s_str(buf, "+"), won);
    text_gold(160, 208, buf, &font_big);
  } else {
    s_int(s_str(buf, "Mise sur le bonus : "), bets[spot_of(kind)]);
    text_sh(160, 210, buf, &font_small, WHITE);
  }
  hints("...");
}

static void draw(void) {
  char buf[24];
  if (state == BONUS) { draw_bonus(); return; }
  vgrad(-4, -4, SW + 8, SH + 8, RGB(55, 15, 90), RGB(10, 4, 28));
  for (int k = 0; k < 2; k++) { /* projecteurs */
    int a = 256 + isin((int)ticks * 6 + k * 400) * 90 / 1024;
    int x = k ? 330 : -10;
    triangle_a(x, 10, x + icos(a - 30) * 320 / 1024, 10 + isin(a - 30) * 320 / 1024,
               x + icos(a + 30) * 320 / 1024, 10 + isin(a + 30) * 320 / 1024, k ? PINK : CYAN, 30);
  }
  /* roue */
  glow(CX, CY, R + 30, state == SPIN ? hue((int)ticks * 30) : PURPLE, 110);
  disc(CX, CY, R + 7, GOLD_D);
  disc(CX, CY, R + 5, GOLD);
  for (int j = -R; j <= R; j++) {
    if (!gfx_visible(CY + j, 1)) continue;
    for (int i = -R; i <= R; i++) {
      int d = i * i + j * j;
      if (d > R * R) continue;
      int a = (iatan2(j, i) - angle) & 1023;
      int k = a * 32 / 1024;
      uint16_t c = seg_color(k);
      if ((a * 32) % 1024 < 70) c = WHITE;
      else if (d < 44 * 44) c = mix(c, BLACK, 110);
      else if (d > 76 * 76) c = mix(c, WHITE, 60);
      pixel(CX + i, CY + j, c);
    }
  }
  for (int k = 0; k < 32; k++) {
    int a = angle + (k * 1024 + 512) / 32, s = SEG[k];
    int x = CX + icos(a) * 62 / 1024, y = CY + isin(a) * 62 / 1024;
    if (s == ONE) text_c(x, y - 6, "1", &font_small, WHITE);
    else if (s <= 9) { char l[2] = {LET[s], 0}; text_sh(x, y - 9, l, &font_big, WHITE); }
    else if (s == DISCO) { disc(x, y, 5, RGB(200, 200, 220)); disc(x - 2, y - 2, 1, WHITE); }
    else text_sh(x, y - 7, s == BAR ? "B" : "V", &font_small, s == VIP ? RED : WHITE);
  }
  for (int k = 0; k < 32; k++) { /* ampoules */
    int a = k * 32;
    bool on = (k + ticks / (state == SPIN ? 2 : 7)) % 4 == 0;
    disc(CX + icos(a) * (R + 3) / 1024, CY + isin(a) * (R + 3) / 1024, 1, on ? WHITE : RGB(120, 80, 10));
  }
  disc(CX, CY, 30, GOLD);
  disc(CX, CY, 27, DARK);
  int s = SEG[under()];
  if (s == ONE) s_str(buf, "1");
  else if (s <= 9) { buf[0] = LET[s]; buf[1] = 0; }
  else s_str(buf, s == BAR ? "BAR" : (s == DISCO ? "DISCO" : "VIP"));
  text_c(CX, CY - (s && s <= 9 ? 10 : 7), buf, s && s <= 9 ? &font_big : &font_small, seg_color(under()));
  triangle(CX - 10, 30, CX + 10, 30, CX, 50, WHITE);
  triangle(CX - 6, 32, CX + 6, 32, CX, 45, RED);

  /* tableau des mises */
  int win_spot = state == RESULT ? spot_of(kind) : -1;
  for (int i = 0; i < 5; i++) {
    int y = 28 + i * 34;
    if (!gfx_visible(y - 3, 36)) continue;
    bool sel = state == BET && i == cur, win = i == win_spot && ((ticks / 5) & 1);
    uint16_t c = i == 0 ? RGB(55, 70, 150) : (i == 1 ? PINK : (i == 2 ? ORANGE : (i == 3 ? PURPLE : GOLD)));
    if (sel) rrect(196, y - 2, 122, 34, 9, (ticks / 5) & 1 ? WHITE : GOLD);
    rrect_grad(198, y, 118, 30, 7, win ? GOLD : mix(c, BLACK, 40), mix(c, BLACK, 170));
    rect_a(203, y + 2, 108, 6, WHITE, 40);
    text(204, y + 1, SPOT[i], &font_small, WHITE);
    text(204, y + 15, PAYS[i], &font_small, win ? BLACK : GOLD);
    if (bets[i]) {
      chip(300, y + 15, 10, RED);
      if (bets[i] >= 1000) s_str(s_int(buf, bets[i] / 1000), "k");
      else s_int(buf, bets[i]);
      text(292 - text_w(buf, &font_small), y + 8, buf, &font_small, WHITE);
    }
  }
  if (state == RESULT) {
    if (won) { s_int(s_str(buf, "+"), won); text_gold(257, 202, buf, &font_big); }
    else text_sh(257, 202, "Perdu !", &font_big, GREY);
    hints("OK : nouvelles mises  Retour : menu");
  } else if (state == BET) {
    stake_badge(209, 200);
    hints("haut/bas:case OK:jeton EXE:lancer +/-");
  } else hints("...");
}

static bool leave(void) {
  if (state == SPIN || state == BONUS) return false;
  if (state == BET && total) {
    balance += total;
    shown_balance = balance;
    clear_bets();
  }
  return true;
}
const game_t game_funky = {"Funky Disco", RGB(220, 60, 170), enter, update, draw, leave};
