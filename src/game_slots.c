/* Machine à sous 3 rouleaux. Taux de retour théorique : environ 97 %. */
#include "casino.h"

enum { CHERRY, LEMON, BELL, STAR, DIAMOND, SEVEN };
static const uint8_t STRIP[20] = {0, 1, 2, 0, 3, 1, 0, 2, 4, 1, 0, 5, 2, 1, 0, 3, 2, 4, 0, 1};
static const int PAY[6] = {8, 12, 18, 40, 60, 300};
#define CELL 52

static int pos[3], from[3], to[3], dur[3]; /* positions en pixels sur la bande */
static int t, spinning, autoplay;
static int32_t bet, won;
static bool played;

static void enter(void) {
  spinning = autoplay = 0;
  played = false;
  for (int i = 0; i < 3; i++) pos[i] = rnd(20) * CELL;
}

static void start(void) {
  if (!(bet = take_bet())) { autoplay = 0; return; }
  spinning = 1;
  t = 0;
  won = 0;
  played = false;
  for (int i = 0; i < 3; i++) {
    from[i] = pos[i] % (20 * CELL);
    dur[i] = 36 + i * 16;
    to[i] = (20 * (2 + i) + rnd(20)) * CELL;
  }
}

static int symbol_at(int reel) { return STRIP[(pos[reel] / CELL) % 20]; }

static void finish(void) {
  int a = symbol_at(0), b = symbol_at(1), c = symbol_at(2);
  spinning = 0;
  played = true;
  if (a == b && b == c) won = bet * PAY[a];
  else if ((a == CHERRY) + (b == CHERRY) + (c == CHERRY) == 2) won = bet * 3 / 2;
  pay(won, bet);
  if (a == b && b == c) {
    for (int i = 0; i < 3; i++) burst(86 + i * 70, 108, 22, 0, 48);
  }
}

static void update(void) {
  if (!spinning) {
    stake_keys(true);
    if (hit(eadk_key_toolbox) || hit(eadk_key_shift)) {
      autoplay = !autoplay;
      toast(autoplay ? "Tirage automatique : OUI" : "Tirage automatique : NON");
      t = 0;
    }
    if (hit_ok() || (autoplay && ++t > (won ? 70 : 24))) start();
    return;
  }
  if (hit(eadk_key_toolbox) || hit(eadk_key_shift)) autoplay = 0;
  t++;
  bool all = true;
  for (int i = 0; i < 3; i++) {
    if (t >= dur[i]) {
      if (t == dur[i]) shake(3);
      pos[i] = to[i];
      continue;
    }
    all = false;
    float r = 1.0f - (float)t / (float)dur[i];
    float back = (float)(to[i] - from[i]) * r * r * r;
    pos[i] = to[i] - (int)back;
  }
  if (all) {
    finish();
    t = 0;
  }
}

void slot_symbol(int s, int x, int y) {
  if (!gfx_visible(y - 24, 48)) return;
  switch (s) {
    case CHERRY:
      line(x - 8, y + 3, x + 4, y - 18, GREEN, 3);
      line(x + 10, y + 6, x + 4, y - 18, GREEN, 3);
      disc(x - 9, y + 8, 10, RGB(215, 20, 50));
      disc(x + 10, y + 10, 10, RGB(190, 10, 40));
      disc(x - 12, y + 5, 3, PINK);
      disc(x + 7, y + 7, 3, PINK);
      break;
    case LEMON:
      for (int i = -8; i <= 8; i += 4) disc(x + i, y, 15 - (i < 0 ? -i : i) / 3, RGB(250, 205, 20));
      triangle(x - 22, y, x - 15, y - 6, x - 15, y + 6, RGB(250, 205, 20));
      triangle(x + 22, y, x + 15, y - 6, x + 15, y + 6, RGB(250, 205, 20));
      disc(x - 6, y - 6, 4, RGB(255, 245, 150));
      break;
    case BELL:
      disc(x, y - 6, 12, ORANGE);
      triangle(x - 12, y - 6, x - 20, y + 12, x + 12, y - 6, ORANGE);
      triangle(x + 12, y - 6, x + 20, y + 12, x - 20, y + 12, ORANGE);
      rrect(x - 21, y + 10, 43, 6, 3, GOLD_D);
      disc(x, y + 19, 4, GOLD_D);
      disc(x - 5, y - 9, 3, GOLD);
      disc(x, y - 20, 3, GOLD_D);
      break;
    case STAR: {
      static const int8_t P[10][2] = {{0, -22}, {6, -7}, {21, -7}, {9, 3}, {13, 19},
                                      {0, 10},  {-13, 19}, {-9, 3}, {-21, -7}, {-6, -7}};
      for (int i = 0; i < 10; i++)
        triangle(x, y, x + P[i][0], y + P[i][1], x + P[(i + 1) % 10][0], y + P[(i + 1) % 10][1],
                 i & 1 ? PURPLE : RGB(195, 120, 255));
      break;
    }
    case DIAMOND:
      triangle(x - 20, y - 6, x - 10, y - 17, x + 10, y - 17, RGB(150, 240, 255));
      triangle(x - 20, y - 6, x + 10, y - 17, x + 20, y - 6, CYAN);
      triangle(x - 20, y - 6, x + 20, y - 6, x, y + 20, RGB(30, 160, 220));
      triangle(x - 8, y - 6, x + 8, y - 6, x, y + 20, CYAN);
      break;
    default:
      text_c(x + 2, y - 17, "7", &font_huge, RGB(90, 0, 15));
      text_c(x - 1, y - 20, "7", &font_huge, RED);
      text_c(x, y - 20, "7", &font_huge, RED);
      rect(x - 14, y + 17, 28, 3, GOLD);
      break;
  }
}

static void draw(void) {
  char buf[32];
  table_bg(RGB(110, 20, 80), DARK);
  frame(38, 40, 244, 138, 16, GOLD, RGB(120, 15, 40));
  bool party = played && won > 0;
  for (int i = 0; i < 20; i++) { /* ampoules */
    int x = i < 10 ? 52 + i * 24 : 52 + (i - 10) * 24, y = i < 10 ? 48 : 170;
    bool on = party ? (ticks / 3 + i) & 1 : ((i + ticks / (spinning ? 2 : 10)) % 4) == 0;
    uint16_t c = party ? hue((int)ticks * 40 + i * 60) : (on ? WHITE : GOLD_D);
    if (on) glow(x, y, 8, c, 140);
    disc(x, y, 3, c);
  }
  for (int r = 0; r < 3; r++) {
    int x = 51 + r * 73;
    vgrad(x, 56, 69, 106, RGB(240, 240, 250), RGB(240, 240, 250));
    gfx_clip(x, 56, 69, 106);
    int base = pos[r] / CELL, off = pos[r] % CELL;
    bool fast = spinning && to[r] - pos[r] > CELL * 6;
    for (int k = -2; k <= 2; k++) {
      int y = 109 - k * CELL + off;
      int s = STRIP[((base + k) % 20 + 20) % 20];
      slot_symbol(s, x + 34, y);
      if (fast) { rect_a(x + 14, y - 34, 3, 24, GREY, 120); rect_a(x + 52, y - 30, 3, 20, GREY, 120); }
    }
    for (int j = 0; j < 26; j++) { /* ombrage du cylindre */
      rect_a(x, 56 + j, 69, 1, BLACK, (26 - j) * 7);
      rect_a(x, 161 - j, 69, 1, BLACK, (26 - j) * 7);
    }
    gfx_noclip();
  }
  uint16_t lc = party && ((ticks / 4) & 1) ? GOLD : RED;
  rect(46, 108, 228, 2, lc);
  triangle(40, 102, 49, 109, 40, 116, GOLD);
  triangle(279, 102, 270, 109, 279, 116, GOLD);

  if (!spinning && played) {
    if (won) {
      s_int(s_str(buf, "+"), won);
      text_sh(160, 181, buf, &font_big, GOLD);
    } else text_sh(160, 181, "Retente ta chance", &font_small, WHITE);
  } else {
    text_sh(160, 183, "777 x300   Diamants x60   Étoiles x40", &font_small, GOLD);
  }
  stake_badge(6, 202);
  button(190, 202, 150, spinning ? "..." : (autoplay ? "AUTO EN COURS" : "OK : LANCER"),
         autoplay ? PURPLE : GREEN, !spinning);
  hints("OK:jouer haut/bas:mise Toolbox:auto");
}

static bool leave(void) { return !spinning; }
const game_t game_slots = {"Machine à sous", RGB(190, 30, 110), enter, update, draw, leave};
