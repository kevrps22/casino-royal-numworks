/* CASINO ROYAL — application NumWorks (.nwa). Jetons fictifs uniquement. */
#include "casino.h"

const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Casino";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

#define NGAMES 17
#define NPAGES ((NGAMES + 7) / 8)
static const game_t *const GAMES[NGAMES] = {
    &game_crash, &game_roulette, &game_blackjack, &game_slots,
    &game_mines, &game_plinko,   &game_poker,     &game_hilo,
    &game_wheel, &game_dice,     &game_coin,      &game_horses,
    &game_keno,  &game_scratch,  &game_baccarat,  &game_tower,
    &game_funky};
static const game_t *current; /* NULL = menu */
static int sel, curtain, intro = 75;

/* ---------------- menu ---------------- */
static void icon(int i, int x, int y) {
  switch (i) {
    case 0: /* fusée */
      triangle(x - 6, y - 6, x, y - 17, x + 6, y - 6, RED);
      rect(x - 6, y - 6, 13, 16, WHITE);
      disc(x, y - 1, 3, BLUE);
      triangle(x - 6, y + 2, x - 12, y + 13, x - 6, y + 10, RED);
      triangle(x + 6, y + 2, x + 12, y + 13, x + 6, y + 10, RED);
      triangle(x - 4, y + 11, x, y + 15 + (int)(ticks / 3 % 4), x + 4, y + 11, ORANGE);
      break;
    case 1: /* roulette */
      disc(x, y, 16, GOLD);
      for (int k = 0; k < 8; k++) {
        int a = k * 128 + (int)ticks * 6;
        triangle(x, y, x + icos(a) * 14 / 1024, y + isin(a) * 14 / 1024,
                 x + icos(a + 128) * 14 / 1024, y + isin(a + 128) * 14 / 1024, k & 1 ? RED : BLACK);
      }
      disc(x, y, 5, GOLD);
      break;
    case 2: /* blackjack */
      for (int k = 0; k < 2; k++) { /* deux petites cartes */
        int cx = x - 21 + k * 17, cy = y - 18 + k * 4;
        rrect(cx - 1, cy - 1, 27, 37, 4, GREY);
        rrect(cx, cy, 25, 35, 3, WHITE);
        text(cx + 3, cy + 1, k ? "V" : "A", &font_small, k ? RED : BLACK);
        suit(cx + 7, cy + 16, k ? 1 : 0, false, k ? RED : BLACK);
      }
      break;
    case 3: /* machine à sous */
      frame(x - 20, y - 15, 40, 30, 6, GOLD, WHITE);
      text_c(x - 10, y - 10, "7", &font_big, RED);
      text_c(x, y - 10, "7", &font_big, RED);
      text_c(x + 10, y - 10, "7", &font_big, RED);
      break;
    case 4: /* mines */
      disc(x, y + 2, 11, BLACK);
      disc(x - 3, y - 1, 3, GREY);
      line(x + 6, y - 6, x + 11, y - 12, GOLD, 2);
      disc(x + 12, y - 13, 2 + (int)(ticks / 4 & 1), ORANGE);
      break;
    case 5: /* plinko */
      for (int r = 0; r < 4; r++)
        for (int k = 0; k <= r; k++) disc(x - r * 5 + k * 10, y - 12 + r * 8, 2, WHITE);
      disc(x + isin((int)ticks * 24) * 12 / 1024, y + 16, 4, PINK);
      break;
    case 6: /* poker */
      for (int k = 0; k < 4; k++) {
        frame(x - 30 + k * 15, y - 14 + (k == 1 || k == 2 ? -3 : 0), 16, 28, 3, GREY, WHITE);
        suit(x - 28 + k * 15, y - 5 + (k == 1 || k == 2 ? -3 : 0), k, false, k == 1 || k == 2 ? RED : BLACK);
      }
      break;
    case 7: /* plus ou moins */
      triangle(x - 12, y - 3, x, y - 16, x + 12, y - 3, GREEN);
      triangle(x - 12, y + 3, x, y + 16, x + 12, y + 3, RED);
      break;
    case 8: /* roue de la fortune */
      disc(x, y + 1, 17, GOLD);
      for (int k = 0; k < 8; k++) {
        int a = k * 128 + (int)ticks * 5;
        triangle(x, y + 1, x + icos(a) * 15 / 1024, y + 1 + isin(a) * 15 / 1024,
                 x + icos(a + 128) * 15 / 1024, y + 1 + isin(a + 128) * 15 / 1024, hue(k * 96));
      }
      disc(x, y + 1, 4, WHITE);
      triangle(x - 4, y - 19, x + 4, y - 19, x, y - 11, WHITE);
      break;
    case 9: /* dés */
      rrect(x - 19, y - 15, 22, 22, 5, WHITE);
      disc(x - 14, y - 10, 2, BLACK); disc(x - 8, y - 4, 2, BLACK); disc(x - 2, y + 2, 2, BLACK);
      rrect(x - 1, y - 3, 22, 22, 5, RED);
      disc(x + 5, y + 3, 2, WHITE); disc(x + 15, y + 13, 2, WHITE);
      disc(x + 15, y + 3, 2, WHITE); disc(x + 5, y + 13, 2, WHITE);
      break;
    case 10: /* pile ou face */
      disc(x, y, 17, GOLD_D);
      disc(x, y - 1, 15, GOLD);
      disc(x, y - 1, 11, RGB(255, 225, 110));
      text_c(x, y - 11, "$", &font_big, GOLD_D);
      break;
    case 11: /* courses */
      for (int k = -1; k <= 1; k++) rect(x - 20, y + k * 7 + 14, 40, 1, GREY);
      rrect(x - 13, y - 5, 22, 12, 6, RGB(170, 100, 45));
      triangle(x + 3, y - 3, x + 12, y - 16, x + 11, y + 1, RGB(170, 100, 45));
      rrect(x + 8, y - 17, 13, 8, 3, RGB(170, 100, 45));
      line(x - 9, y + 5, x - 14, y + 15, RGB(110, 60, 25), 3);
      line(x + 5, y + 5, x + 11, y + 15, RGB(110, 60, 25), 3);
      line(x - 12, y - 1, x - 21, y + 5, BLACK, 3);
      break;
    case 12: /* keno */
      for (int k = 0; k < 3; k++) {
        int bx = x - 13 + k * 13, by = y + (k == 1 ? -7 : 5) + isin((int)ticks * 20 + k * 300) * 2 / 1024;
        disc(bx, by, 9, k == 0 ? BLUE : (k == 1 ? RED : GREEN));
        disc(bx, by, 5, WHITE);
      }
      break;
    case 13: /* grattage */
      rrect(x - 21, y - 14, 42, 30, 4, GOLD);
      for (int k = 0; k < 3; k++) rrect(x - 18 + k * 13, y - 3, 11, 14, 2, GREY);
      text_c(x, y - 15, "$$$", &font_small, RGB(120, 20, 40));
      line(x - 14, y + 9, x - 2, y - 1, WHITE, 3);
      break;
    case 14: /* baccarat */
      chip(x - 9, y + 5, 11, BLUE);
      chip(x + 9, y + 5, 11, RED);
      chip(x, y - 8, 11, GREEN);
      break;
    case 15: /* tour */
      for (int k = 0; k < 4; k++)
        for (int j = 0; j < 3; j++)
          rrect(x - 17 + j * 12, y + 10 - k * 9, 10, 7, 2, j == (k % 3) ? GOLD : RGB(120, 90, 160));
      break;
    default: /* boule disco */
      glow(x, y, 26, hue((int)ticks * 12), 120);
      line(x, y - 22, x, y - 14, GREY, 1);
      disc(x, y, 14, RGB(150, 150, 170));
      for (int j = -12; j < 12; j += 4)
        for (int i = -12; i < 12; i += 4)
          if (i * i + j * j < 140)
            rect(x + i, y + j, 3, 3, mix(RGB(90, 90, 120), WHITE, ((i + j + (int)ticks / 3) * 37) & 255));
      disc(x - 5, y - 5, 2, WHITE);
      break;
  }
}

static void backdrop(void) {
  table_bg(RGB(75, 18, 95), RGB(8, 4, 20));
  rays(160, 30, 280, PURPLE, 18);
  for (int i = 0; i < 36; i++) { /* étoiles scintillantes */
    int x = (i * 137 + 31) % SW, y = (i * 91 + 17) % SH;
    blend(x, y, WHITE, 128 + isin((int)ticks * 12 + i * 97) / 8);
  }
}
static void marquee(int y) {
  for (int i = 0; i < 27; i++) {
    bool on = ((i + ticks / 5) % 3) == 0;
    int x = 4 + i * 12;
    if (on) glow(x, y, 7, GOLD, 170);
    disc(x, y, 2, on ? WHITE : GOLD_D);
  }
}

static void menu_draw(void) {
  static const char *const SHORT[NGAMES] = {"Fusée", "Roulette", "Blackjack", "Slots",
      "Mines", "Plinko", "Poker", "+ ou -", "Roue", "Dés", "Pièce", "Courses",
      "Keno", "Grattage", "Baccarat", "Tour", "Funky"};
  static const char *const DESC[NGAMES] = {
      "Encaisse avant le BOUM !", "Roulette européenne", "Approche 21 sans dépasser",
      "Aligne 3 symboles", "Évite les bombes", "Lâche les billes", "Vidéo poker",
      "Devine la carte suivante", "Tourne et croise les doigts", "Sous, sur ou pile 7 ?",
      "Pile ou face, quitte ou double", "Parie sur un cheval", "Choisis tes numéros",
      "Trouve 3 symboles identiques", "Joueur, banque ou égalité", "Grimpe étage par étage",
      "Roue disco et bonus géants"};
  backdrop();
  marquee(3);
  const char *title = "CASINO ROYAL";
  for (int i = 0; title[i]; i++) {
    char s[2] = {title[i], 0};
    if (title[i] != ' ') text_gold(50 + i * 20, 10 + isin((int)ticks * 20 - i * 70) * 2 / 1024, s, &font_huge);
  }
  int page = sel / 8;
  for (int k = 0; k < 8; k++) {
    int i = page * 8 + k;
    if (i >= NGAMES) continue;
    int x = 4 + (k % 4) * 79, y = 53 + (k / 4) * 74;
    bool s = i == sel;
    if (!gfx_visible(y - 8, 82)) continue;
    if (s) {
      y -= 2;
      glow(x + 37, y + 35, 52, hue((int)ticks * 24), 150);
      rrect(x - 3, y - 3, 81, 76, 13, hue((int)ticks * 24));
    } else {
      rect_a(x + 4, y + 5, 75, 69, BLACK, 90);
    }
    rrect_grad(x, y, 75, 70, 10, mix(GAMES[i]->color, s ? WHITE : BLACK, s ? 40 : 100),
               mix(GAMES[i]->color, BLACK, 215));
    rect_a(x + 8, y + 2, 59, 12, WHITE, 28);
    if (s) rect_a(x + 8 + (int)(ticks * 4 % 80) * 3 / 4, y + 2, 5, 66, WHITE, 45);
    icon(i, x + 37, y + 27);
    text_sh(x + 37, y + 54, SHORT[i], &font_small, s ? WHITE : RGB(205, 205, 220));
  }
  rrect(26, 199, 268, 15, 7, BLACK);
  text_c(160, 200, DESC[sel], &font_small, GOLD);
  if (page) triangle(8, 206, 16, 201, 16, 211, WHITE);
  if (page < NPAGES - 1) triangle(312, 206, 304, 201, 304, 211, WHITE);
  for (int p = 0; p < NPAGES; p++) disc(160 - (NPAGES - 1) * 8 + p * 16, 219, p == page ? 3 : 2, p == page ? GOLD : GREY);
  char buf[32];
  s_int(s_str(buf, "Solde : "), shown_balance);
  rect(0, 225, SW, 15, BLACK);
  text(6, 226, buf, &font_small, GOLD);
  text(SW - 6 - text_w("OK : jouer", &font_small), 226, "OK : jouer", &font_small, RGB(190, 190, 210));
  fx_draw();
}

static void intro_draw(void) {
  int t = 75 - intro;
  backdrop();
  rays(160, 100, 260, GOLD, t < 40 ? t : 40);
  marquee(12);
  marquee(228);
  int drop = t < 18 ? (18 - t) * (18 - t) / 2 : 0;
  text_gold(160, 62 - drop, "CASINO", &font_huge);
  text_gold(160, 104 + drop, "ROYAL", &font_huge);
  for (int k = 0; k < 5; k++)
    chip(60 + k * 50, 172 + isin(t * 24 + k * 200) * 8 / 1024, 15, hue(k * 150));
  if (t > 25) text_sh(160, 205, "17 jeux - jetons fictifs", &font_small, WHITE);
  fx_draw();
}

static void menu_update(void) {
  if (balance < 5) {
    balance += 1000;
    toast("La banque t'offre 1000 jetons !");
    coins(30);
  }
  if (hit(eadk_key_left)) sel = (sel + NGAMES - 1) % NGAMES;
  if (hit(eadk_key_right)) sel = (sel + 1) % NGAMES;
  if (hit(eadk_key_up) || hit(eadk_key_down)) {
    int n = sel / 8 * 8 + (sel % 8 + 4) % 8;
    if (n < NGAMES) sel = n;
  }
  if (hit_ok()) {
    current = GAMES[sel];
    curtain = 12;
    fx_reset();
    current->enter();
  }
}

/* Rideau de théâtre qui s'ouvre à chaque changement d'écran. */
static void curtain_draw(void) {
  if (!curtain) return;
  int w = 160 * curtain / 12;
  for (int side = 0; side < 2; side++) {
    int x0 = side ? SW - w : 0;
    for (int i = 0; i < w; i += 4) {
      int d = side ? i : w - i;
      rect(x0 + i, 0, 4, SH, mix(RGB(190, 15, 45), RGB(60, 0, 15), (isin(d * 40) + 1024) / 9));
    }
    rect(side ? x0 : x0 + w - 3, 0, 3, SH, GOLD);
  }
}

/* ---------------- boucle principale ---------------- */
static void game_scene(void) {
  int sx, sy;
  fx_shake_offset(&sx, &sy);
  gfx_offset(sx, sy);
  current->draw();
  gfx_noclip();
  gfx_offset(0, 0);
  hud(current->name, current->color);
  fx_draw();
  curtain_draw();
}
static void menu_scene(void) {
  if (intro) intro_draw();
  else {
    menu_draw();
    curtain_draw();
  }
}

static void read_keys(void) {
  static uint8_t held[64];
  uint64_t now = eadk_keyboard_scan();
  uint64_t hits = now & ~keys_down;
  for (int k = 0; k <= eadk_key_down + 1; k++) { /* répétition des flèches */
    if (!((now >> k) & 1)) held[k] = 0;
    else if (++held[k] > 10) { hits |= (uint64_t)1 << k; held[k] = 7; }
  }
  keys_down = now;
  keys_hit = hits;
}

int main(int argc, char *argv[]) {
  (void)argc;
  (void)argv;
  keys_down = eadk_keyboard_scan(); /* ignore la touche qui a lancé l'app */
  deck_shuffle();
  for (;;) {
    uint64_t start = eadk_timing_millis();
    read_keys();
    if (hit(eadk_key_home) || hit(eadk_key_on_off)) break;
    ticks++;
    if (curtain) curtain--;
    if (intro) {
      if (keys_hit) intro = 0;
      else if (--intro == 40) confetti(60);
    } else if (!current) {
      menu_update();
    } else if (hit(eadk_key_back)) {
      if (current->leave()) {
        current = 0;
        curtain = 12;
        fx_reset();
      } else {
        toast("Termine d'abord la manche !");
      }
    } else {
      current->update();
    }
    fx_update();
    gfx_render(current ? game_scene : menu_scene);
    uint64_t spent = eadk_timing_millis() - start;
    if (spent < 33) eadk_timing_msleep((uint32_t)(33 - spent));
  }
  return 0;
}
