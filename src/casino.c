#include "casino.h"

int32_t balance = 1000, shown_balance = 1000;
uint32_t ticks;
uint64_t keys_down, keys_hit;

int rnd(int n) {
  uint32_t lim = 0xFFFFFFFFu - 0xFFFFFFFFu % (uint32_t)n, r;
  do r = eadk_random(); while (r >= lim);
  return (int)(r % (uint32_t)n);
}

/* ---------------- mise ---------------- */
static const int32_t STEPS[] = {5, 10, 25, 50, 100, 250, 500, 1000, 5000};
#define NSTEPS ((int)(sizeof STEPS / sizeof *STEPS))
static int step = 2;

int32_t stake(void) { return STEPS[step] < balance ? STEPS[step] : balance; }

void stake_keys(bool arrows) {
  if (hit(eadk_key_plus) || (arrows && hit(eadk_key_up))) { if (step < NSTEPS - 1) step++; }
  if (hit(eadk_key_minus) || (arrows && hit(eadk_key_down))) { if (step > 0) step--; }
}

bool take_amount(int32_t a) {
  if (a <= 0 || a > balance) { toast("Pas assez de jetons !"); return false; }
  balance -= a;
  shown_balance = balance;
  return true;
}
int32_t take_bet(void) {
  int32_t a = stake();
  if (a <= 0) { toast("Plus de jetons : Retour au menu"); return 0; }
  return take_amount(a) ? a : 0;
}

void pay(int32_t amount, int32_t bet) {
  if (amount <= 0) return;
  balance = amount > 999999999 - balance ? 999999999 : balance + amount;
  if (amount >= bet * 10) {
    banner("JACKPOT !", amount, 75);
    confetti(70);
    coins(30);
    shake(18);
  } else if (amount > bet) {
    banner(amount >= bet * 3 ? "GROS GAIN !" : "GAGNÉ !", amount, 45);
    coins(amount >= bet * 3 ? 30 : 14);
  }
}

/* ---------------- effets ---------------- */
enum { P_SPARK, P_CONFETTI, P_COIN };
typedef struct {
  int16_t x, y, vx, vy; /* 1/16 de pixel */
  uint16_t color;
  uint8_t life, kind;
} part_t;
#define NPART 140
static part_t parts[NPART];
static int part_next;

static void spawn(int x, int y, int vx, int vy, uint16_t color, int life, int kind) {
  part_t *p = &parts[part_next];
  part_next = (part_next + 1) % NPART;
  p->x = (int16_t)(x * 16);
  p->y = (int16_t)(y * 16);
  p->vx = (int16_t)vx;
  p->vy = (int16_t)vy;
  p->color = color;
  p->life = (uint8_t)life;
  p->kind = (uint8_t)kind;
}

void burst(int x, int y, int n, uint16_t color, int speed) {
  for (int i = 0; i < n; i++) {
    int a = rnd(1024), v = speed * (4 + rnd(13));
    spawn(x, y, icos(a) * v / 1024, isin(a) * v / 1024, color ? color : hue(rnd(768)), 14 + rnd(18), P_SPARK);
  }
}
void confetti(int n) {
  for (int i = 0; i < n; i++)
    spawn(rnd(SW), -rnd(80), rnd(41) - 20, 20 + rnd(40), hue(rnd(768)), 90 + rnd(60), P_CONFETTI);
}
void coins(int n) {
  for (int i = 0; i < n; i++)
    spawn(100 + rnd(120), SH + rnd(30), rnd(81) - 40, -(100 + rnd(80)), GOLD, 60 + rnd(20), P_COIN);
}

static char toast_msg[48], banner_title[24];
static int toast_t, banner_t, banner_len, shake_t;
static int32_t banner_amount;

void toast(const char *msg) { s_str(toast_msg, msg); toast_t = 60; }
void banner(const char *title, int32_t amount, int frames) {
  s_str(banner_title, title);
  banner_amount = amount;
  banner_t = banner_len = frames;
}
void shake(int frames) { shake_t = frames; }
void fx_reset(void) {
  for (int i = 0; i < NPART; i++) parts[i].life = 0;
  toast_t = banner_t = shake_t = 0;
}

void fx_update(void) {
  for (int i = 0; i < NPART; i++) {
    part_t *p = &parts[i];
    if (!p->life) continue;
    p->life--;
    p->x = (int16_t)(p->x + p->vx);
    p->y = (int16_t)(p->y + p->vy);
    if (p->kind == P_SPARK) p->vy = (int16_t)(p->vy + 3);
    else if (p->kind == P_COIN) p->vy = (int16_t)(p->vy + 6);
    else p->vx = (int16_t)(p->vx + rnd(9) - 4);
    if (p->y > (SH + 40) * 16) p->life = 0;
  }
  if (toast_t) toast_t--;
  if (banner_t) banner_t--;
  if (shake_t) shake_t--;
  int32_t d = balance - shown_balance;
  if (d > 0) shown_balance += d / 8 + 1;
  else shown_balance = balance;
}

void fx_shake_offset(int *x, int *y) {
  *x = shake_t ? (int)((ticks * 7) % 7) - 3 : 0;
  *y = shake_t ? (int)((ticks * 5) % 5) - 2 : 0;
}

void fx_draw(void) {
  if (banner_t) {
    char buf[24];
    int age = banner_len - banner_t;
    int w = age < 8 ? 40 + age * 30 : 270;
    int x = 160 - w / 2, y = 84;
    uint16_t c = hue((int)ticks * 40);
    if (age >= 8) rays(160, 114, 150, GOLD, 40);
    rrect(x - 3, y - 3, w + 6, 66, 14, c);
    rrect_grad(x, y, w, 60, 12, RGB(90, 20, 90), DARK);
    if (age >= 8) {
      text_sh(160, y + 5, banner_title, &font_big, (ticks / 4) & 1 ? GOLD : WHITE);
      char *p = s_str(buf, "+");
      s_int(p, banner_amount);
      text_gold(160, y + 29, buf, &font_big);
      for (int i = 0; i < 14; i++)
        disc(x + 8 + i * 19, y - 2, 2, (i + ticks / 3) & 1 ? WHITE : GOLD_D);
    }
  }
  for (int i = 0; i < NPART; i++) {
    const part_t *p = &parts[i];
    if (!p->life) continue;
    int x = p->x / 16, y = p->y / 16;
    if (p->kind == P_SPARK) {
      rect(x - 1, y - 1, p->life > 8 ? 3 : 2, p->life > 8 ? 3 : 2, p->color);
      blend(x - p->vx / 16, y - p->vy / 16, p->color, 140);
    } else if (p->kind == P_CONFETTI) {
      if (((p->life + i) / 5) & 1) rect(x, y, 5, 3, p->color);
      else rect(x + 1, y - 1, 3, 5, mix(p->color, WHITE, 90));
    } else {
      int w = icos((p->life + i) * 60) * 5 / 1024;
      if (w < 0) w = -w;
      rrect(x - w, y - 5, 2 * w + 2, 11, 5, GOLD_D);
      if (w > 1) rrect(x - w + 1, y - 4, 2 * w, 9, 4, GOLD);
    }
  }
  if (toast_t) {
    int w = text_w(toast_msg, &font_small) + 20;
    frame(160 - w / 2, 200, w, 22, 8, GOLD, DARK);
    text_c(160, 205, toast_msg, &font_small, WHITE);
  }
}

/* ---------------- habillage ---------------- */
void rays(int cx, int cy, int len, uint16_t color, int alpha) {
  for (int k = 0; k < 10; k++) {
    int a = k * 1024 / 10 + (int)ticks * 3;
    triangle_a(cx, cy, cx + icos(a) * len / 1024, cy + isin(a) * len / 1024,
               cx + icos(a + 40) * len / 1024, cy + isin(a + 40) * len / 1024, color, alpha);
  }
}

void table_bg(uint16_t center, uint16_t edge) {
  vgrad(-4, -4, SW + 8, 124, edge, center);
  vgrad(-4, 120, SW + 8, 124, center, edge);
  /* faisceau de projecteur */
  triangle_a(160, -40, 20, 240, 300, 240, WHITE, 9);
  triangle_a(160, -40, 80, 240, 240, 240, WHITE, 9);
  /* texture du tapis */
  for (int y = 28; y < 224; y += 7) {
    if (!gfx_visible(y, 1)) continue;
    for (int x = (y / 7 & 1) * 5; x < SW; x += 10) blend(x, y, WHITE, 22);
  }
  /* reflets flottants */
  for (int i = 0; i < 7; i++) {
    int x = (i * 97 + 20 + isin((int)ticks * 3 + i * 150) / 40) % SW;
    int y = 250 - (int)((ticks / (2 + i % 3) + i * 53) % 270);
    glow(x, y, 5 + i % 4 * 3, mix(center, WHITE, 150), 70);
  }
}

void chip(int x, int y, int r, uint16_t color) {
  disc(x + 1, y + 2, r, BLACK);
  disc(x, y, r, color);
  for (int k = 0; k < 6; k++) {
    int a = k * 1024 / 6;
    disc(x + icos(a) * (r - 2) / 1024, y + isin(a) * (r - 2) / 1024, r > 9 ? 2 : 1, WHITE);
  }
  disc(x, y, r * 3 / 5, WHITE);
  disc(x, y, r * 3 / 5 - 1, mix(color, BLACK, 60));
}

void hud(const char *title, uint16_t color) {
  vgrad(0, 0, SW, 22, mix(color, BLACK, 110), mix(color, BLACK, 200));
  rect_a(0, 0, SW, 9, WHITE, 30);
  rect(0, 22, SW, 1, GOLD);
  rect(0, 23, SW, 1, GOLD_D);
  text(8, 2, title, &font_big, WHITE);
  char buf[16];
  s_int(buf, shown_balance);
  int w = text_w(buf, &font_big) + 28;
  rrect(SW - w - 4, 2, w, 19, 9, BLACK);
  disc(SW - w + 5, 11, 6, GOLD);
  disc(SW - w + 5, 11, 3, GOLD_D);
  text(SW - w + 15, 2, buf, &font_big, shown_balance < balance ? WHITE : GOLD);
}

void hints(const char *s) {
  rect(0, 225, SW, 15, BLACK);
  text_c(160, 226, s, &font_small, RGB(190, 190, 210));
}

void stake_badge(int x, int y) {
  char buf[24];
  s_int(s_str(buf, "Mise "), stake());
  frame(x, y, 96, 20, 9, GOLD, DARK);
  text_c(x + 48, y + 4, buf, &font_small, GOLD);
}

void button(int cx, int y, int w, const char *label, uint16_t color, bool active) {
  if (active) /* halo pulsant */
    rect_a(cx - w / 2 - 3, y - 3, w + 6, 28, color, 60 + isin((int)ticks * 40) / 24);
  rrect(cx - w / 2, y, w, 22, 9, active ? WHITE : mix(color, BLACK, 130));
  rrect_grad(cx - w / 2 + 2, y + 2, w - 4, 18, 7, color, mix(color, BLACK, 120));
  rect_a(cx - w / 2 + 7, y + 3, w - 14, 6, WHITE, 55); /* reflet */
  text_sh(cx, y + 5, label, &font_small, WHITE);
}

/* ---------------- cartes ---------------- */
static uint8_t deck[52];
static int deck_pos;

void deck_shuffle(void) {
  for (int i = 0; i < 52; i++) deck[i] = (uint8_t)i;
  for (int i = 51; i > 0; i--) {
    int j = rnd(i + 1);
    uint8_t t = deck[i];
    deck[i] = deck[j];
    deck[j] = t;
  }
  deck_pos = 0;
}
int deck_draw(void) {
  if (deck_pos >= 52) deck_shuffle();
  return deck[deck_pos++];
}

void draw_card(int x, int y, int card, bool hidden, int width) {
  static const char *const R[13] = {"2", "3", "4", "5", "6", "7", "8", "9", "10", "V", "D", "R", "A"};
  if (!gfx_visible(y, CARD_H + 3)) return;
  if (width > CARD_W) width = CARD_W;
  if (width < 4) width = 4;
  x += (CARD_W - width) / 2;
  rect_a(x + 3, y + 3, width, CARD_H, BLACK, 100);
  rrect(x, y, width, CARD_H, 5, RGB(100, 100, 120));
  rrect_grad(x + 1, y + 1, width - 2, CARD_H - 2, 4, WHITE, RGB(215, 215, 228));
  if (hidden) {
    rrect_grad(x + 3, y + 3, width - 6, CARD_H - 6, 3, RED, RGB(90, 10, 40));
    if (width == CARD_W)
      for (int j = 0; j < 5; j++)
        for (int i = 0; i < 4; i++) {
          int px = x + 8 + i * 8, py = y + 9 + j * 9;
          triangle(px - 3, py, px, py - 3, px + 3, py, GOLD_D);
          triangle(px - 3, py, px, py + 3, px + 3, py, GOLD_D);
        }
    return;
  }
  if (width < CARD_W) return;
  int s = card / 13, r = card % 13;
  uint16_t c = (s == 1 || s == 2) ? RGB(205, 20, 45) : RGB(20, 20, 35);
  text(x + 3, y + 2, R[r], &font_small, c);
  suit(x + 3, y + 15, s, false, c);
  if (r >= 9 && r <= 11) { /* figures : médaillon couronné */
    rrect_grad(x + 14, y + 5, 22, 46, 3, RGB(255, 225, 120), RGB(215, 160, 50));
    rrect(x + 16, y + 7, 18, 42, 2, mix(c, WHITE, 190));
    int cx = x + 25, cy = y + 19;
    triangle(cx - 8, cy + 4, cx - 8, cy - 7, cx - 2, cy + 4, GOLD_D);
    triangle(cx - 4, cy + 4, cx, cy - (r == 11 ? 11 : 8), cx + 4, cy + 4, GOLD_D);
    triangle(cx + 2, cy + 4, cx + 8, cy - 7, cx + 8, cy + 4, GOLD_D);
    rect(cx - 8, cy + 3, 17, 4, GOLD);
    disc(cx, cy + 5, 1, RED);
    if (r == 10) disc(cx, cy - 10, 2, PINK);
    suit(cx - 5, cy + 13, s, false, c);
  } else {
    suit(x + 12, y + 27, s, true, c);
  }
}
