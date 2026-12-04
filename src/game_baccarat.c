/* Baccarat punto banco (sabot rebattu à chaque coup). */
#include "casino.h"

static const char *const NAME[3] = {"JOUEUR x2", "ÉGALITÉ x9", "BANQUE x1.95"};
static int choice, state, t, p[3], b[3], np, nb, born_p[3], born_b[3];
static int32_t bet, won;

static void enter(void) { state = 0; choice = 0; np = nb = 0; }

static int pips(int card) {
  int r = card % 13;
  return r == 12 ? 1 : (r >= 8 ? 0 : r + 2);
}
static int total(const int *h, int n) {
  int s = 0;
  for (int i = 0; i < n; i++) s += pips(h[i]);
  return s % 10;
}

static void give_p(void) { p[np] = deck_draw(); born_p[np++] = (int)ticks; }
static void give_b(void) { b[nb] = deck_draw(); born_b[nb++] = (int)ticks; }

/* Règle officielle de la troisième carte de la banque. */
static bool bank_draws(void) {
  int s = total(b, nb);
  if (np == 2) return s <= 5;
  int c = pips(p[2]);
  if (s <= 2) return true;
  if (s == 3) return c != 8;
  if (s == 4) return c >= 2 && c <= 7;
  if (s == 5) return c >= 4 && c <= 7;
  if (s == 6) return c == 6 || c == 7;
  return false;
}

static void resolve(void) {
  int sp = total(p, np), sb = total(b, nb);
  int result = sp > sb ? 0 : (sp == sb ? 1 : 2);
  won = 0;
  if (choice == result) won = result == 0 ? bet * 2 : (result == 1 ? bet * 9 : bet + (int32_t)((int64_t)bet * 95 / 100));
  else if (result == 1) won = bet; /* égalité : mise rendue */
  state = 2;
  pay(won, bet);
}

static void update(void) {
  if (state != 1) {
    stake_keys(true);
    if (hit(eadk_key_left)) choice = (choice + 2) % 3;
    if (hit(eadk_key_right)) choice = (choice + 1) % 3;
    if (hit_ok() && (bet = take_bet())) {
      deck_shuffle();
      np = nb = 0;
      state = 1;
      t = 0;
    }
    return;
  }
  t++;
  if (t == 1 || t == 21) give_p();
  else if (t == 11 || t == 31) give_b();
  else if (t == 48) {
    bool natural = total(p, 2) >= 8 || total(b, 2) >= 8;
    if (natural) resolve();
    else if (total(p, 2) <= 5) give_p();
  } else if (t == 66) {
    if (bank_draws()) give_b();
  } else if (t == 84) resolve();
}

static void hand(const int *h, const int *born, int n, int cx) {
  for (int i = 0; i < n; i++) {
    int x = cx - 66 + i * 44, age = (int)ticks - born[i];
    if (age < 6) draw_card(140 + (x - 140) * age / 6, 28 + 40 * age / 6, h[i], true, CARD_W);
    else if (age < 12) draw_card(x, 68, h[i], age < 9, CARD_W * (age < 9 ? 9 - age : age - 9) / 3);
    else draw_card(x, 68, h[i], false, CARD_W);
  }
}

static void draw(void) {
  char buf[16];
  table_bg(RGB(110, 20, 60), RGB(30, 4, 20));
  rect_a(159, 30, 2, 118, GOLD, 120);
  text_sh(80, 32, "JOUEUR", &font_big, CYAN);
  text_sh(240, 32, "BANQUE", &font_big, ORANGE);
  hand(p, born_p, np, 90);
  hand(b, born_b, nb, 250);
  for (int side = 0; side < 2; side++) {
    int x = side ? 240 : 80, n = side ? nb : np;
    if (!n) continue;
    s_int(buf, total(side ? b : p, n));
    chip(x, 140, 14, side ? ORANGE : BLUE);
    text_c(x, 130, buf, &font_big, WHITE);
  }
  if (state == 2) {
    int sp = total(p, np), sb = total(b, nb);
    frame(78, 146, 164, 24, 9, won > bet ? GOLD : WHITE, DARK);
    text_c(160, 151, sp > sb ? "Le joueur gagne" : (sp < sb ? "La banque gagne" : "Égalité"), &font_small, WHITE);
  }
  for (int i = 0; i < 3; i++)
    button(55 + i * 105, 176, 102, NAME[i], i == 1 ? GREEN : (i ? ORANGE : BLUE), i == choice);
  stake_badge(112, 203);
  hints(state == 1 ? "..." : "< > : pari  OK : jouer  haut/bas");
}
static bool leave(void) { return state != 1; }
const game_t game_baccarat = {"Baccarat", RGB(170, 40, 90), enter, update, draw, leave};
