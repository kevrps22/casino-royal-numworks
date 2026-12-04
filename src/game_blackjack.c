/* Blackjack : le croupier tire jusqu'à 17, blackjack payé 3 pour 2. */
#include "casino.h"

enum { BET, DEAL, PLAYER, DEALER, DONE };
typedef struct {
  int card[12], born[12], n;
} hand_t;
static hand_t me, bank;
static int state, timer, choice, reveal_t;
static int32_t bet, won;
static const char *msg;

static int value(const hand_t *h, int upto) {
  int v = 0, aces = 0;
  for (int i = 0; i < upto; i++) {
    int r = h->card[i] % 13;
    if (r == 12) { v += 11; aces++; }
    else v += r >= 8 ? 10 : r + 2;
  }
  while (v > 21 && aces--) v -= 10;
  return v;
}
static void give(hand_t *h) {
  if (h->n >= 12) return;
  h->card[h->n] = deck_draw();
  h->born[h->n] = (int)ticks;
  h->n++;
}

static void enter(void) { state = BET; me.n = bank.n = 0; msg = 0; }

static void finish(void) {
  int p = value(&me, me.n), d = value(&bank, bank.n);
  bool bj = p == 21 && me.n == 2, dbj = d == 21 && bank.n == 2;
  won = 0;
  if (p > 21) msg = "Tu dépasses 21 !";
  else if (bj && !dbj) { msg = "BLACKJACK !"; won = bet + bet * 3 / 2; }
  else if (dbj && !bj) msg = "Blackjack du croupier";
  else if (d > 21) { msg = "Le croupier saute !"; won = bet * 2; }
  else if (p > d) { msg = "Tu gagnes !"; won = bet * 2; }
  else if (p == d) { msg = "Égalité"; won = bet; }
  else msg = "Le croupier gagne";
  state = DONE;
  pay(won, bet);
  if (won > bet) burst(160, 120, 40, 0, 48);
  else if (!won) shake(8);
}

static void stand(void) {
  state = DEALER;
  timer = 0;
  reveal_t = (int)ticks;
}

static void update(void) {
  if (state == BET || state == DONE) {
    stake_keys(true);
    if (hit_ok() && (bet = take_bet())) {
      deck_shuffle();
      me.n = bank.n = 0;
      state = DEAL;
      timer = 0;
      msg = 0;
    }
    return;
  }
  timer++;
  if (state == DEAL) {
    if (timer % 8 == 1) {
      int k = timer / 8;
      if (k < 4) give(k & 1 ? &bank : &me);
      else {
        if (value(&me, 2) == 21) stand();
        else { state = PLAYER; choice = 0; }
      }
    }
    return;
  }
  if (state == PLAYER) {
    bool can_double = me.n == 2 && balance >= bet;
    int n = can_double ? 3 : 2;
    if (hit(eadk_key_left)) choice = (choice + n - 1) % n;
    if (hit(eadk_key_right)) choice = (choice + 1) % n;
    if (choice >= n) choice = 0;
    if (hit_ok()) {
      if (choice == 0) {
        give(&me);
        int v = value(&me, me.n);
        if (v > 21) finish();
        else if (v == 21) stand();
      } else if (choice == 1) {
        stand();
      } else if (take_amount(bet)) {
        bet *= 2;
        give(&me);
        if (value(&me, me.n) > 21) finish();
        else stand();
      }
    }
    return;
  }
  /* DEALER */
  if (timer % 18 == 0) {
    bool bj = me.n == 2 && value(&me, 2) == 21;
    if (!bj && value(&bank, bank.n) < 17) give(&bank);
    else finish();
  }
}

static void draw_hand(const hand_t *h, int y, bool hide_second) {
  int step = h->n > 5 ? 180 / h->n : 34;
  int x0 = 160 - ((h->n - 1) * step + CARD_W) / 2;
  for (int i = 0; i < h->n; i++) {
    int age = (int)ticks - h->born[i];
    int x = x0 + i * step, yy = y, width = CARD_W;
    bool hidden = hide_second && i == 1;
    if (age < 7) { /* glisse depuis le sabot */
      x = 275 + (x - 275) * age / 7;
      yy = 30 + (y - 30) * age / 7;
      hidden = true;
    }
    if (h == &bank && i == 1 && !hide_second) { /* retournement */
      int a = (int)ticks - reveal_t;
      if (a < 10) {
        width = CARD_W * (a < 5 ? 5 - a : a - 5) / 5;
        hidden = a < 5;
      }
    }
    draw_card(x, yy, h->card[i], hidden, width);
  }
}

static void total_badge(int y, int v) {
  char buf[8];
  s_int(buf, v);
  frame(14, y, 40, 26, 10, v > 21 ? RED : GOLD, DARK);
  text_c(34, y + 3, buf, &font_big, v > 21 ? RED : WHITE);
}

static void draw(void) {
  table_bg(RGB(15, 125, 75), RGB(4, 40, 28));
  for (int i = -150; i <= 150; i += 2) { /* arc doré du tapis */
    int y = 122 - i * i / 900;
    rect(160 + i, y, 2, 2, GOLD_D);
  }
  text_c(160, 125, "LE CROUPIER TIRE JUSQU'À 17", &font_small, RGB(120, 190, 150));
  for (int i = 3; i >= 0; i--) draw_card(272 - i, 28 - i, 0, true, CARD_W);
  bool hide = state == DEAL || state == PLAYER;
  draw_hand(&bank, 42, hide);
  draw_hand(&me, 140, false);
  if (bank.n) total_badge(56, hide ? value(&bank, 1) : value(&bank, bank.n));
  if (me.n) total_badge(154, value(&me, me.n));
  if (bet && state != BET) {
    for (int i = 0; i < 4; i++) chip(292, 178 - i * 4, 13, i & 1 ? BLUE : RED);
    char buf[12];
    s_int(buf, bet);
    text_sh(292, 186, buf, &font_small, GOLD);
  }
  if (state == BET) {
    text_gold(160, 62, "BLACKJACK", &font_huge);
    draw_card(118, 140, 12 + 0, false, CARD_W);
    draw_card(158, 136, 13 + 9, false, CARD_W);
    button(160, 200, 130, "OK : DISTRIBUER", GREEN, true);
    stake_badge(6, 202);
    hints("OK : jouer  haut/bas : mise  Retour");
  } else if (state == PLAYER) {
    button(70, 200, 90, "TIRER", GREEN, choice == 0);
    button(165, 200, 90, "RESTER", RED, choice == 1);
    if (me.n == 2 && balance >= bet) button(260, 200, 90, "DOUBLER", PURPLE, choice == 2);
    hints("gauche/droite : choisir  OK : valider");
  } else if (state == DONE) {
    frame(55, 106, 210, 28, 10, won > bet ? GOLD : (won ? WHITE : RED), DARK);
    text_c(160, 111, msg, &font_big, won > bet ? GOLD : (won ? WHITE : RED));
    button(160, 200, 130, "OK : REJOUER", BLUE, true);
    stake_badge(6, 202);
    hints("OK : rejouer  haut/bas : mise  Retour");
  } else {
    hints("...");
  }
}

static bool leave(void) { return state == BET || state == DONE; }
const game_t game_blackjack = {"Blackjack", RGB(20, 120, 170), enter, update, draw, leave};
