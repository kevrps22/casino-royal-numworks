/* Plinko : 8 rangées de clous, jusqu'à 10 billes à la fois. Retour ~99 %. */
#include "casino.h"

#define ROWS 8
#define NBALL 10
#define STEP_T 6
static const int MULT10[ROWS + 1] = {130, 30, 13, 7, 4, 7, 13, 30, 130};
typedef struct {
  int t, active;
  uint8_t path;
  int32_t bet;
} ball_t;
static ball_t balls[NBALL];
static int flash[ROWS + 1];
static int32_t last_win;

static void enter(void) {
  for (int i = 0; i < NBALL; i++) balls[i].active = 0;
  for (int i = 0; i <= ROWS; i++) flash[i] = 0;
  last_win = -1;
}

static int slot_of(uint8_t path) {
  int n = 0;
  for (int i = 0; i < ROWS; i++) n += (path >> i) & 1;
  return n;
}

static void update(void) {
  stake_keys(true);
  if (hit_ok()) {
    for (int i = 0; i < NBALL; i++) {
      if (balls[i].active) continue;
      int32_t b = take_bet();
      if (b) balls[i] = (ball_t){0, 1, (uint8_t)rnd(256), b};
      break;
    }
  }
  for (int i = 0; i <= ROWS; i++)
    if (flash[i]) flash[i]--;
  for (int i = 0; i < NBALL; i++) {
    ball_t *b = &balls[i];
    if (!b->active) continue;
    if (++b->t >= (ROWS + 1) * STEP_T) {
      int s = slot_of(b->path);
      b->active = 0;
      flash[s] = 15;
      last_win = (int32_t)((int64_t)b->bet * MULT10[s] / 10);
      pay(last_win, b->bet);
      burst(32 + s * 32, 196, MULT10[s] >= 30 ? 40 : 10, MULT10[s] >= 13 ? GOLD : GREY, 36);
    }
  }
}

static void ball_pos(const ball_t *b, int *x, int *y) {
  int row = b->t / STEP_T, f = b->t % STEP_T;
  int rights = 0;
  for (int i = 0; i < row - 1 && i < ROWS; i++) rights += (b->path >> i) & 1;
  if (row == 0) { /* chute vers le premier clou */
    *x = 160;
    *y = 26 + 16 * f / STEP_T;
    return;
  }
  int r = row - 1;
  int x0 = 160 - r * 16 + rights * 32;
  int x1 = x0 + (((b->path >> r) & 1) ? 16 : -16);
  *x = x0 + (x1 - x0) * f / STEP_T;
  *y = 42 + r * 18 + 18 * f * f / (STEP_T * STEP_T) - isin(f * 512 / STEP_T) * 8 / 1024;
}

static void draw(void) {
  char buf[16];
  table_bg(RGB(55, 25, 110), DARK);
  for (int r = 0; r < ROWS; r++)
    for (int k = 0; k <= r; k++) {
      int x = 160 - r * 16 + k * 32, y = 48 + r * 18;
      if (!gfx_visible(y - 8, 16)) continue;
      bool lit = false;
      for (int i = 0; i < NBALL; i++) {
        if (!balls[i].active) continue;
        int bx, by;
        ball_pos(&balls[i], &bx, &by);
        if ((bx - x) * (bx - x) + (by + 6 - y) * (by + 6 - y) < 80) lit = true;
      }
      if (lit) glow(x, y, 11, CYAN, 220);
      disc(x, y, 3, lit ? WHITE : RGB(190, 190, 230));
    }
  for (int s = 0; s <= ROWS; s++) {
    int x = 32 + s * 32, y = 193 + (flash[s] ? 3 : 0);
    int d = s < 4 ? 4 - s : s - 4;
    uint16_t c = mix(GOLD, RED, d * 64);
    if (flash[s]) { glow(x, y + 9, 26, c, 200); c = WHITE; }
    rrect_grad(x - 15, y, 30, 18, 5, c, mix(c, BLACK, 100));
    if (MULT10[s] >= 100) s_int(buf, MULT10[s] / 10);
    else {
      char *p = s_int(buf, MULT10[s] / 10);
      p = s_str(p, ".");
      s_int(p, MULT10[s] % 10);
    }
    text_c(x, y + 3, buf, &font_small, BLACK);
  }
  for (int i = 0; i < NBALL; i++) {
    if (!balls[i].active) continue;
    int x, y;
    ball_pos(&balls[i], &x, &y);
    glow(x, y, 12, PINK, 150);
    disc(x, y, 6, PINK);
    disc(x - 2, y - 2, 2, WHITE);
  }
  stake_badge(6, 28);
  if (last_win >= 0) {
    s_int(s_str(buf, "+"), last_win);
    text_sh(276, 30, buf, &font_big, GOLD);
  }
  hints("OK : lâcher une bille  haut/bas : mise");
}

static bool leave(void) {
  for (int i = 0; i < NBALL; i++)
    if (balls[i].active) return false;
  return true;
}
const game_t game_plinko = {"Plinko", RGB(140, 60, 220), enter, update, draw, leave};
