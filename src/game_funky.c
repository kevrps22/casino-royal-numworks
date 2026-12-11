/* Funky Disco : roue de 64 cases inspirée du jeu télévisé Funky Time.
 * Cases : 1 (x30), lettres P-L-A-Y F-U-N-K T-I-M-E (2 chacune), bonus Bar (4),
 * Stayin' Alive (3), Disco (2) et VIP Disco (1). Retour théorique ~94-95 %. */
#include "casino.h"

enum { ONE = 0, BAR = 13, STAY, DISCO, VIP }; /* 1..12 = lettres */
#define NSPOT 17
static const char LET[] = " PLAYFUNKTIME";
static const uint8_t BAR_M[8] = {5, 7, 10, 12, 15, 20, 25, 28};           /* moyenne 15,25 */
static const uint8_t STAY_T[10] = {6, 8, 10, 12, 15, 18, 22, 25, 35, 52}; /* moyenne 20,3 */
static const uint8_t DISCO_M[12] = {10, 12, 15, 18, 20, 25, 30, 35, 40, 50, 50, 60}; /* 30,4 ; VIP x2 */
enum { BET, SPIN, BONUS, RESULT };
#define SPIN_T 150
#define R 88
#define CX 98
#define CY 128
static uint8_t SEG[64];
static int state, t, angle, from, delta, cur, kind;
static int32_t bets[NSPOT], total, won;
/* bonus */
static int bt, mult, done_t;
static int bar_vals[3], bar_pick, bar_go;
static int stay_steps[6], stay_n;
static int disco_tiles[12], path[10];

static void build_wheel(void) {
  static const uint8_t ODD_BONUS[8] = {BAR, STAY, BAR, DISCO, BAR, STAY, BAR, DISCO};
  int l = 0, b = 0;
  for (int j = 0; j < 32; j++) {
    SEG[2 * j] = j == 8 ? STAY : (j == 24 ? VIP : ONE);
    SEG[2 * j + 1] = j % 4 == 3 ? ODD_BONUS[b++] : (uint8_t)(1 + l++ % 12);
  }
}

static int under(void) { return ((768 - angle) & 1023) / 16; }
static void clear_bets(void) {
  for (int i = 0; i < NSPOT; i++) bets[i] = 0;
  total = 0;
}
static void enter(void) {
  build_wheel();
  state = BET;
  cur = 0;
  clear_bets();
}

static uint16_t spot_color(int s, int k) {
  if (s == ONE) return (k & 2) ? RGB(250, 200, 40) : RGB(240, 165, 25);
  if (s <= 4) return RGB(235, 70, 50);   /* PLAY */
  if (s <= 8) return RGB(230, 50, 150);  /* FUNK */
  if (s <= 12) return RGB(30, 170, 190); /* TIME */
  if (s == BAR) return RGB(40, 170, 70);
  if (s == STAY) return RGB(40, 90, 220);
  if (s == DISCO) return PURPLE;
  return RGB(25, 20, 30); /* VIP */
}

/* ---------------- tableau des mises ---------------- */
static void spot_rect(int i, int *x, int *y, int *w, int *h, int *row) {
  if (i == 0) { *x = 196; *y = 27; *w = 120; *h = 20; *row = 0; }
  else if (i <= 12) {
    int k = i - 1;
    *x = 196 + (k % 4) * 30; *y = 50 + (k / 4) * 20; *w = 28; *h = 18; *row = 1 + k / 4;
  } else {
    int k = i - 13;
    *x = 196 + (k % 2) * 61; *y = 113 + (k / 2) * 34; *w = 59; *h = 31; *row = 4 + k / 2;
  }
}

static void move(int dx, int dy) {
  int x, y, w, h, row;
  spot_rect(cur, &x, &y, &w, &h, &row);
  int cx = x + w / 2;
  if (dx) {
    int best = cur, bd = 9999;
    for (int i = 0; i < NSPOT; i++) {
      int x2, y2, w2, h2, r2;
      spot_rect(i, &x2, &y2, &w2, &h2, &r2);
      if (r2 != row || i == cur) continue;
      int d = (x2 + w2 / 2 - cx) * dx;
      if (d < 0) d += 1000; /* boucle */
      if (d < bd) { bd = d; best = i; }
    }
    cur = best;
  } else {
    int target = (row + dy + 6) % 6, best = cur, bd = 9999;
    for (int i = 0; i < NSPOT; i++) {
      int x2, y2, w2, h2, r2;
      spot_rect(i, &x2, &y2, &w2, &h2, &r2);
      int d = x2 + w2 / 2 - cx;
      if (d < 0) d = -d;
      if (r2 == target && d < bd) { bd = d; best = i; }
    }
    cur = best;
  }
}

/* ---------------- bonus ---------------- */
static void start_bonus(void) {
  state = BONUS;
  bt = 0;
  done_t = -1;
  if (kind == BAR) {
    int idx[8] = {0, 1, 2, 3, 4, 5, 6, 7};
    for (int i = 0; i < 3; i++) {
      int j = i + rnd(8 - i), v = idx[i];
      idx[i] = idx[j];
      idx[j] = v;
      bar_vals[i] = BAR_M[idx[i]];
    }
    bar_pick = 1;
    bar_go = -1;
  } else if (kind == STAY) {
    int left = STAY_T[rnd(10)];
    stay_n = 3 + rnd(3);
    for (int i = 0; i < stay_n; i++) {
      int rest = stay_n - i;
      int v = rest == 1 ? left : left * (50 + rnd(80)) / 100 / rest + 1;
      if (v > left - (rest - 1)) v = left - (rest - 1);
      stay_steps[i] = v;
      left -= v;
    }
  } else {
    for (int i = 0; i < 12; i++) disco_tiles[i] = DISCO_M[i] * (kind == VIP ? 2 : 1);
    for (int i = 11; i > 0; i--) {
      int j = rnd(i + 1), v = disco_tiles[i];
      disco_tiles[i] = disco_tiles[j];
      disco_tiles[j] = v;
    }
    for (int i = 0; i < 10; i++) path[i] = rnd(12);
  }
  confetti(50);
}

static void bonus_done(int m) {
  mult = m;
  done_t = bt;
  won = bets[kind] * m;
  burst(160, 120, 50, 0, 56);
  shake(8);
}

static void bonus_update(void) {
  bt++;
  if (done_t >= 0) {
    if (bt - done_t > 50) { state = RESULT; pay(won, total); }
    return;
  }
  if (kind == BAR) {
    if (bar_go < 0) {
      if (hit(eadk_key_left)) bar_pick = (bar_pick + 2) % 3;
      if (hit(eadk_key_right)) bar_pick = (bar_pick + 1) % 3;
      if (hit_ok() || bt > 300) bar_go = bt;
    } else if (bt - bar_go == 75) bonus_done(bar_vals[bar_pick]);
  } else if (kind == STAY) {
    if (bt % 30 == 0) {
      int k = bt / 30; /* arrivée sur la case k-1 */
      if (k <= stay_n) burst(34 + (k - 1) * 50, 112, 14, GOLD, 26);
      if (k == stay_n + 1) {
        int s = 0;
        for (int i = 0; i < stay_n; i++) s += stay_steps[i];
        bonus_done(s);
      }
    }
  } else if (bt == 10 * 14 + 10) {
    bonus_done(disco_tiles[path[9]]);
  }
}

/* ---------------- logique ---------------- */
static void update(void) {
  if (state == RESULT) {
    if (hit_ok()) { state = BET; clear_bets(); }
    return;
  }
  if (state == BONUS) { bonus_update(); return; }
  if (state == BET) {
    angle = (angle + 1) & 1023;
    stake_keys(false);
    if (hit(eadk_key_up)) move(0, -1);
    if (hit(eadk_key_down)) move(0, 1);
    if (hit(eadk_key_left)) move(-1, 0);
    if (hit(eadk_key_right)) move(1, 0);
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
        int seg = rnd(64);
        int target = 768 - (seg * 16 + 8) + rnd(9) - 4;
        from = angle;
        delta = 5 * 1024 + ((target - from) & 1023);
        state = SPIN;
        t = 0;
      }
    }
    return;
  }
  /* SPIN */
  int before = under();
  t++;
  float r = 1.0f - (float)t / SPIN_T;
  angle = (from + delta - (int)((float)delta * r * r * r)) & 1023;
  if (before != under() && t > SPIN_T / 2) burst(CX, CY - R - 4, 1, WHITE, 14);
  if (t < SPIN_T) return;
  kind = SEG[under()];
#ifdef FUNKY_FORCE /* tests : force un bonus */
  kind = FUNKY_FORCE;
#endif
  if (kind >= BAR && bets[kind]) { start_bonus(); return; }
  won = 0;
  if (kind == ONE) won = bets[0] * 2;
  else if (kind < BAR) won = bets[kind] * 30;
  else toast("Bonus sans mise...");
  state = RESULT;
  pay(won, total);
}

/* ---------------- dessin des bonus ---------------- */
static void disco_ball(int x, int y, int r) {
  for (int k = 0; k < 8; k++) {
    int a = k * 128 + (int)ticks * 4;
    triangle_a(x, y, x + icos(a) * 260 / 1024, y + isin(a) * 260 / 1024,
               x + icos(a + 22) * 260 / 1024, y + isin(a + 22) * 260 / 1024, hue(k * 96 + (int)ticks * 6), 30);
  }
  line(x, 24, x, y - r, GREY, 1);
  glow(x, y, r + 14, WHITE, 70);
  disc(x, y, r, RGB(150, 150, 170));
  for (int j = -r; j < r; j += 4)
    for (int i = -r; i < r; i += 4) {
      if (i * i + j * j >= (r - 2) * (r - 2)) continue;
      rect(x + i, y + j, 3, 3, mix(RGB(90, 90, 120), WHITE, ((i / 4 + j / 4 + (int)ticks / 3) * 37) & 255));
    }
  disc(x - r / 3, y - r / 3, r / 5, WHITE);
}

static void mult_text(char *buf, int m) { s_int(s_str(buf, "x"), m); }

static void result_line(void) {
  char buf[24];
  if (done_t >= 0) {
    s_int(s_str(buf, "+"), won);
    text_gold(160, 206, buf, &font_big);
  } else {
    s_int(s_str(buf, "Ta mise : "), bets[kind]);
    text_sh(160, 210, buf, &font_small, WHITE);
  }
}

static void draw_bar(void) {
  char buf[16];
  vgrad(-4, -4, SW + 8, 150, RGB(40, 20, 10), RGB(90, 45, 20));
  for (int s = 0; s < 1; s++) { /* étagère et bouteilles */
    int y = 40;
    rect(0, y + 22, SW, 4, RGB(150, 95, 45));
    for (int b = 0; b < 16; b++) {
      int x = 8 + b * 20 + s * 9;
      uint16_t c = hue(b * 140 + s * 300);
      rrect(x, y, 10, 22, 3, mix(c, BLACK, 80));
      rect(x + 3, y - 6, 4, 7, mix(c, BLACK, 120));
      rect_a(x + 2, y + 3, 2, 14, WHITE, 90);
    }
  }
  vgrad(-4, 150, SW + 8, 94, RGB(120, 70, 30), RGB(50, 25, 10));
  rect(0, 150, SW, 3, GOLD_D);
  text_gold(160, 28, "BAR", &font_big);
  for (int i = 0; i < 3; i++) {
    int x = 70 + i * 90, y = 106;
    bool sel = i == bar_pick;
    int fill = bar_go < 0 ? 0 : (bt - bar_go) * 48 / 70;
    if (fill > 48) fill = 48;
    if (sel) glow(x, y + 30, 50, bar_go < 0 ? WHITE : GOLD, (ticks / 4) & 1 ? 180 : 120);
    /* verre : trapèze */
    triangle_a(x - 26, y, x + 26, y, x - 18, y + 56, WHITE, 70);
    triangle_a(x + 26, y, x + 18, y + 56, x - 18, y + 56, WHITE, 70);
    if (fill) {
      int ly = y + 56 - fill, half = 18 + (56 - fill + 0) * 8 / 56;
      uint16_t c = hue(i * 250 + 60);
      triangle(x - half, ly, x + half, ly, x - 18, y + 56, c);
      triangle(x + half, ly, x + 18, y + 56, x - 18, y + 56, c);
      for (int b = 0; b < 4; b++) disc(x - 10 + b * 7, y + 50 - (bt * (2 + b) + b * 13) % (fill > 6 ? fill : 6), 1, WHITE);
    }
    rect(x - 18, y + 56, 37, 3, WHITE);
    rect(x - 2, y + 59, 4, 14, WHITE);
    rect(x - 14, y + 73, 29, 3, WHITE);
    if (bar_go >= 0 && fill >= 48) {
      mult_text(buf, bar_vals[i]);
      frame(x - 30, y - 30, 60, 24, 8, sel ? GOLD : GREY, DARK);
      text_c(x, y - 28, buf, &font_big, sel ? GOLD : WHITE);
    } else {
      frame(x - 30, y - 30, 60, 24, 8, sel ? WHITE : GREY, DARK);
      text_c(x, y - 28, "?", &font_big, WHITE);
    }
    if (sel && bar_go < 0) triangle(x - 7, y + 82, x + 7, y + 82, x, y + 76, GOLD);
  }
  result_line();
  hints(bar_go < 0 ? "< > : choisis ton verre  OK : servir" : "Le barman remplit...");
}

static void taxi(int x, int y) {
  rect_a(x - 26, y + 14, 54, 4, BLACK, 100);
  rrect(x - 26, y - 4, 52, 16, 5, RGB(250, 200, 30));
  rrect(x - 15, y - 15, 30, 13, 5, RGB(250, 200, 30));
  rect(x - 12, y - 12, 11, 8, RGB(120, 190, 240));
  rect(x + 2, y - 12, 11, 8, RGB(120, 190, 240));
  for (int k = 0; k < 8; k++) rect(x - 24 + k * 6, y + 3, 3, 3, (k & 1) ? BLACK : WHITE);
  disc(x - 15, y + 12, 6, BLACK);
  disc(x + 15, y + 12, 6, BLACK);
  disc(x - 15, y + 12, 2, GREY);
  disc(x + 15, y + 12, 2, GREY);
  glow(x + 27, y + 2, 10, GOLD, 160);
}

static void draw_stay(void) {
  char buf[16];
  vgrad(-4, -4, SW + 8, 160, RGB(10, 10, 40), RGB(60, 25, 90));
  for (int b = 0; b < 9; b++) { /* immeubles */
    int x = b * 37 - 4, h = 40 + (b * 53) % 50;
    rect(x, 150 - h, 34, h, RGB(25, 20, 45));
    for (int wy = 150 - h + 6; wy < 146; wy += 10)
      for (int wx = x + 4; wx < x + 30; wx += 9)
        if (((wx * 7 + wy * 3 + b) % 5) < 2) rect(wx, wy, 5, 5, ((wx + wy + (int)ticks / 20) % 7) ? GOLD : ORANGE);
  }
  rect(0, 150, SW, 75, RGB(50, 50, 60));
  for (int k = 0; k < 9; k++) rect(k * 40 - (int)(ticks * 3 % 40), 196, 24, 3, WHITE);
  text_gold(160, 28, "STAYIN' ALIVE", &font_big);
  int sum = 0, k = bt / 30;
  for (int i = 0; i <= stay_n; i++) {
    int x = 12 + i * 50, y = 96;
    bool seen = i < k;
    bool stop = i == stay_n;
    uint16_t c = stop ? RED : RGB(40, 90, 220);
    if (seen && !stop) sum += stay_steps[i];
    rrect(x - 2, y - 2, 48, 34, 7, seen ? WHITE : GREY);
    rrect_grad(x, y, 44, 30, 6, seen ? mix(c, WHITE, 60) : RGB(60, 60, 80), seen ? c : RGB(30, 30, 45));
    if (seen) {
      if (stop) s_str(buf, "STOP");
      else s_int(s_str(buf, "+"), stay_steps[i]);
      text_sh(x + 22, y + 8, buf, &font_small, WHITE);
    } else text_c(x + 22, y + 7, "?", &font_big, GREY);
  }
  /* le taxi avance de case en case */
  int seg = bt / 30, f = bt % 30;
  if (seg > stay_n) { seg = stay_n; f = 30; }
  int x0 = seg ? 34 + (seg - 1) * 50 : -30, x1 = 34 + seg * 50;
  int f2 = f < 20 ? f : 20;
  taxi(x0 + (x1 - x0) * f2 / 20, 168 + (f2 < 20 ? isin((int)ticks * 120) * 2 / 1024 : 0));
  mult_text(buf, sum);
  text_sh(160, 54, buf, &font_huge, done_t >= 0 ? GOLD : WHITE);
  result_line();
  hints("Le taxi ramasse les multiplicateurs...");
}

static void dancer(int x, int y, int step) {
  int a = isin(step) * 6 / 1024;
  line(x - 4, y - 4, x - 8 - a, y + 10, RGB(250, 190, 40), 3);
  line(x + 4, y - 4, x + 8 + a, y + 10, RGB(250, 190, 40), 3);
  rrect(x - 7, y - 26, 14, 24, 4, ORANGE);
  rect(x - 2, y - 24, 4, 10, PINK);
  line(x - 6, y - 22, x - 16, y - 34 - a, ORANGE, 3);
  line(x + 6, y - 22, x + 15, y - 12 + a, ORANGE, 3);
  disc(x, y - 33, 7, RGB(230, 170, 120));
  rrect(x - 8, y - 43, 16, 7, 3, RGB(70, 40, 20));
  rect(x - 6, y - 35, 12, 3, BLACK);
}

static void tile_pos(int i, int *x, int *y) { *x = 14 + (i % 6) * 50; *y = 100 + (i / 6) * 48; }

static void draw_disco(void) {
  char buf[16];
  bool vip = kind == VIP;
  vgrad(-4, -4, SW + 8, SH + 8, vip ? RGB(60, 45, 10) : RGB(40, 10, 70), RGB(8, 4, 24));
  disco_ball(160, 48, 20);
  text_gold(160, 76, vip ? "VIP DISCO" : "DISCO", &font_big);
  int hop = bt < 10 ? 0 : (bt - 10) / 14, f = bt < 10 ? 0 : (bt - 10) % 14;
  if (hop > 9) { hop = 9; f = 14; }
  int at = path[hop > 0 ? hop - 1 : 0], to = path[hop];
  if (hop == 0) at = to;
  for (int i = 0; i < 12; i++) {
    int x, y;
    tile_pos(i, &x, &y);
    if (!gfx_visible(y - 4, 52)) continue;
    bool on = done_t >= 0 ? i == path[9] : i == to;
    uint16_t c = vip ? mix(GOLD, hue(i * 64), 80) : hue(i * 64 + (int)ticks * 10);
    if (on) glow(x + 23, y + 20, 34, done_t >= 0 ? GOLD : WHITE, 180);
    rrect_grad(x, y, 46, 42, 6, mix(c, on ? WHITE : BLACK, on ? 100 : 90), mix(c, BLACK, 190));
    rect_a(x + 4, y + 3, 38, 6, WHITE, 40);
    mult_text(buf, disco_tiles[i]);
    text_sh(x + 23, y + 3, buf, &font_small, on ? WHITE : RGB(225, 225, 235));
  }
  int ax, ay, bx, by;
  tile_pos(at, &ax, &ay);
  tile_pos(to, &bx, &by);
  int ff = f > 10 ? 10 : f;
  int x = ax + (bx - ax) * ff / 10 + 23, y = ay + (by - ay) * ff / 10 + 38 - isin(ff * 51) * 18 / 1024;
  dancer(x, y, (int)ticks * 60);
  if (done_t >= 0) { /* multiplicateur gagné au-dessus du danseur */
    mult_text(buf, disco_tiles[path[9]]);
    frame(x - 30, y - 74, 60, 24, 8, GOLD, DARK);
    text_c(x, y - 72, buf, &font_big, GOLD);
  }
  result_line();
  hints("Mr Funk danse...");
}

/* ---------------- dessin principal ---------------- */
static void label(char *buf, int s) {
  if (s == ONE) s_str(buf, "1");
  else if (s < BAR) { buf[0] = LET[s]; buf[1] = 0; }
  else s_str(buf, s == BAR ? "BAR" : (s == STAY ? "STAYIN'" : (s == DISCO ? "DISCO" : "VIP")));
}

static void draw(void) {
  char buf[24];
  if (state == BONUS) {
    if (kind == BAR) draw_bar();
    else if (kind == STAY) draw_stay();
    else draw_disco();
    return;
  }
  vgrad(-4, -4, SW + 8, SH + 8, RGB(55, 15, 90), RGB(10, 4, 28));
  for (int i = 0; i < 60; i++) { /* murs de points lumineux */
    int x = (i * 53) % SW, y = 30 + (i * 37) % 190;
    glow(x, y, 4, hue(i * 40 + (int)ticks * 8), 120);
  }
  glow(CX, CY, R + 30, state == SPIN ? hue((int)ticks * 30) : RGB(250, 160, 30), 110);
  disc(CX, CY, R + 7, RGB(110, 60, 20));
  disc(CX, CY, R + 5, RGB(170, 100, 40));
  for (int j = -R; j <= R; j++) {
    if (!gfx_visible(CY + j, 1)) continue;
    for (int i = -R; i <= R; i++) {
      int d = i * i + j * j;
      if (d > R * R) continue;
      int a = (iatan2(j, i) - angle) & 1023;
      int k = a / 16;
      uint16_t c = spot_color(SEG[k], k);
      if (a % 16 == 0) c = mix(c, WHITE, 150);
      else if (d < 40 * 40) c = mix(c, BLACK, 120);
      else if (SEG[k] == VIP && d > 60 * 60) c = (a % 16 < 3 || a % 16 > 13) ? GOLD : c;
      pixel(CX + i, CY + j, c);
    }
  }
  for (int k = 0; k < 64; k++) {
    int a = angle + k * 16 + 8, s = SEG[k];
    int x = CX + icos(a) * 74 / 1024, y = CY + isin(a) * 74 / 1024;
    char l[2] = {0, 0};
    if (s == ONE) l[0] = '1';
    else if (s < BAR) l[0] = LET[s];
    else l[0] = s == BAR ? 'B' : (s == STAY ? 'S' : (s == DISCO ? 'D' : 'V'));
    text_c(x, y - 6, l, &font_small, s == ONE ? RGB(90, 40, 0) : (s == VIP ? GOLD : WHITE));
    if (s >= BAR) {
      int x2 = CX + icos(a) * 55 / 1024, y2 = CY + isin(a) * 55 / 1024;
      disc(x2, y2, 3, s == VIP ? GOLD : WHITE);
    }
  }
  for (int k = 0; k < 32; k++) {
    int a = k * 32;
    bool on = (k + ticks / (state == SPIN ? 2 : 7)) % 4 == 0;
    disc(CX + icos(a) * (R + 3) / 1024, CY + isin(a) * (R + 3) / 1024, 1, on ? WHITE : RGB(120, 80, 10));
  }
  disc(CX, CY, 32, GOLD);
  disc(CX, CY, 29, DARK);
  int s = SEG[under()];
  label(buf, s);
  if (s > ONE && s < BAR) text_c(CX, CY - 10, buf, &font_big, spot_color(s, 0));
  else if (s == STAY) {
    text_c(CX, CY - 13, "STAYIN'", &font_small, spot_color(s, 0) | 0x18E3);
    text_c(CX, CY, "ALIVE", &font_small, WHITE);
  } else if (s == VIP) {
    text_c(CX, CY - 13, "VIP", &font_small, GOLD);
    text_c(CX, CY, "DISCO", &font_small, GOLD);
  } else text_c(CX, CY - 7, buf, s == ONE ? &font_big : &font_small, s == ONE ? GOLD : WHITE);
  triangle(CX - 10, 28, CX + 10, 28, CX, 48, WHITE);
  triangle(CX - 6, 30, CX + 6, 30, CX, 43, RED);

  /* tableau des mises */
  int win = state == RESULT ? kind : -1;
  for (int i = 0; i < NSPOT; i++) {
    int x, y, w, h, row;
    spot_rect(i, &x, &y, &w, &h, &row);
    if (!gfx_visible(y - 3, h + 6)) continue;
    bool sel = state == BET && i == cur, lit = i == win && ((ticks / 5) & 1);
    uint16_t c = spot_color(i, 0);
    if (sel) rrect(x - 2, y - 2, w + 4, h + 4, 6, (ticks / 5) & 1 ? WHITE : GOLD);
    rrect_grad(x, y, w, h, 5, lit ? GOLD : mix(c, WHITE, 40), lit ? GOLD_D : mix(c, BLACK, 120));
    if (i >= BAR) {
      static const char *const N[4] = {"BAR", "STAYIN'", "DISCO", "VIP"};
      text_c(x + w / 2, y + 2, N[i - BAR], &font_small, i == VIP ? GOLD : WHITE);
      if (i == STAY) text_c(x + w / 2, y + 15, "ALIVE", &font_small, WHITE);
      if (i == VIP) text_c(x + w / 2, y + 15, "DISCO", &font_small, GOLD);
    } else {
      label(buf, i);
      text_c(x + w / 2, y + (h - 13) / 2, buf, &font_small, i == ONE ? RGB(90, 40, 0) : WHITE);
    }
    if (bets[i]) disc(x + w - 4, y + 4, 3, RED);
  }
  if (state == RESULT) {
    if (won) { s_int(s_str(buf, "+"), won); text_gold(257, 198, buf, &font_big); }
    else text_sh(257, 198, "Perdu !", &font_big, GREY);
    hints("OK : nouvelles mises  Retour : menu");
  } else if (state == BET) {
    char *p = s_str(buf, cur == ONE ? "1 : x2" : (cur < BAR ? "Lettre : x30" : "Bonus"));
    if (bets[cur]) { p = s_str(p, "  mis "); s_int(p, bets[cur]); }
    text(198, 182, buf, &font_small, WHITE);
    stake_badge(209, 202);
    hints("flèches:case OK:jeton EXE:lancer +/-");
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
const game_t game_funky = {"Funky Disco", RGB(240, 150, 30), enter, update, draw, leave};
