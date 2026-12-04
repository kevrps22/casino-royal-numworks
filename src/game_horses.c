/* Course de six chevaux ; cote = 95 % / probabilité. */
#include "casino.h"

static const int WEIGHT[6] = {30, 22, 18, 14, 10, 6};
static const char *const NAME[6] = {"Éclair", "Tornade", "Biscotte", "Comète", "Pistache", "Turbo"};
static int state, pick, t, winner, finish_t[6], phase[6];
static int32_t bet, won;
#define TRACK 246

static int odds(int h) { return 9500 / WEIGHT[h]; } /* centièmes */
static void enter(void) { state = 0; pick = 0; t = 0; }

static int position(int h) {
  if (state == 0) return 0;
  int p = t * 1000 / finish_t[h];
  if (p >= 1000) return TRACK;
  p += isin(t * 14 + phase[h]) * 70 / 1024 * (1000 - p) / 1000;
  if (p < 0) p = 0;
  return p * TRACK / 1000;
}

static void update(void) {
  if (state != 1) {
    if (hit(eadk_key_up)) { pick = (pick + 5) % 6; state = 0; }
    if (hit(eadk_key_down)) { pick = (pick + 1) % 6; state = 0; }
    stake_keys(false);
    if (hit_ok() && (bet = take_bet())) {
      int r = rnd(100);
      for (winner = 0; r >= WEIGHT[winner]; winner++) r -= WEIGHT[winner];
      for (int h = 0; h < 6; h++) {
        finish_t[h] = h == winner ? 150 : 158 + rnd(45);
        phase[h] = rnd(1024);
      }
      state = 1;
      t = 0;
    }
    return;
  }
  t++;
  if (t % 6 == 0)
    for (int h = 0; h < 6; h++) burst(26 + position(h), 52 + h * 28, 1, RGB(190, 150, 100), 10);
  if (t == finish_t[winner]) burst(278, 40 + winner * 28, 30, 0, 44);
  if (t >= 172) {
    state = 2;
    won = pick == winner ? (int32_t)((int64_t)bet * odds(pick) / 100) : 0;
    pay(won, bet);
  }
}

static void horse(int x, int y, uint16_t silk, int step) {
  uint16_t coat = RGB(150, 85, 35), dark = RGB(80, 42, 15);
  int a = isin(step) * 5 / 1024;
  line(x - 8, y + 2, x - 12 - a, y + 11, dark, 2);
  line(x - 5, y + 2, x - 4 + a, y + 11, coat, 2);
  line(x + 4, y + 2, x + 2 - a, y + 11, dark, 2);
  line(x + 7, y + 2, x + 11 + a, y + 11, coat, 2);
  line(x - 10, y - 2, x - 17, y + 2 + a / 2, BLACK, 2);
  rrect(x - 11, y - 5, 22, 10, 5, coat);
  triangle(x + 5, y - 3, x + 12, y - 13, x + 11, y + 1, coat);
  rrect(x + 9, y - 14, 11, 7, 3, coat);
  line(x + 9, y - 13, x + 5, y - 4, BLACK, 2);
  rrect(x - 4, y - 12, 8, 9, 3, silk); /* jockey */
  disc(x + 3, y - 14, 3, silk);
}

static void draw(void) {
  char buf[32];
  static const uint16_t SILK[6] = {RED, BLUE, GREEN, GOLD, PURPLE, PINK};
  vgrad(0, 0, SW, 32, RGB(60, 140, 230), RGB(150, 200, 255));
  for (int h = 0; h < 6; h++) {
    int y = 32 + h * 28;
    rect(0, y, SW, 28, (h & 1) ? RGB(165, 110, 60) : RGB(180, 122, 68));
    rect(0, y, SW, 1, RGB(235, 225, 200));
  }
  for (int k = 0; k < 21; k++) /* ligne d'arrivée */
    for (int i = 0; i < 2; i++) rect(284 + i * 6, 32 + k * 8, 6, 8, (k + i) & 1 ? BLACK : WHITE);
  rect(0, 200, SW, 25, RGB(30, 90, 45));
  for (int h = 0; h < 6; h++) {
    int y = 47 + h * 28, x = 26 + position(h);
    if (h == pick) rect_a(0, 33 + h * 28, SW, 27, GOLD, 55);
    if (state == 0) {
      disc(10, y - 1, 7, SILK[h]);
      s_int(buf, h + 1);
      text_c(10, y - 8, buf, &font_small, WHITE);
      horse(34, y, SILK[h], 0);
      text(62, y - 8, NAME[h], &font_small, WHITE);
      s_mult(buf, odds(h));
      text(200, y - 8, buf, &font_small, h == pick ? WHITE : GOLD);
    } else {
      horse(x, y, SILK[h], state == 1 && t < finish_t[h] ? t * 90 + phase[h] : 0);
    }
  }
  if (state == 2) {
    frame(60, 92, 200, 48, 10, won ? GOLD : RED, DARK);
    char *p = s_str(buf, "Vainqueur : ");
    s_str(p, NAME[winner]);
    text_c(160, 98, buf, &font_small, WHITE);
    if (won) { s_int(s_str(buf, "+"), won); text_gold(160, 116, buf, &font_big); }
    else text_c(160, 114, "Perdu !", &font_big, RED);
  }
  char *p = s_str(buf, "Ton cheval : ");
  s_str(p, NAME[pick]);
  text(108, 206, buf, &font_small, WHITE);
  stake_badge(4, 202);
  hints(state == 1 ? "Allez !" : "haut/bas : cheval  OK : partir  +/-");
}
static bool leave(void) { return state != 1; }
const game_t game_horses = {"Courses", RGB(40, 140, 70), enter, update, draw, leave};
