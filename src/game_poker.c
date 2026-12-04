/* Vidéo poker « valets ou mieux » (table 9/6). */
#include "casino.h"

enum { BET, HOLD, DONE };
static const char *const NAME[10] = {"Rien",         "Valets ou mieux", "Double paire", "Brelan",
                                     "Suite",        "Couleur",         "Full",         "Carré",
                                     "Quinte flush", "QUINTE ROYALE"};
static const int PAY[10] = {0, 1, 2, 3, 4, 6, 9, 25, 50, 800};
static int state, hand[5], cur, result, born[5];
static bool held[5];
static int32_t bet, won;

static void enter(void) { state = BET; result = 0; }

static int evaluate(void) {
  int cnt[13] = {0}, pairs = 0, trips = 0, quads = 0, high = 0;
  bool flush = true;
  for (int i = 0; i < 5; i++) {
    cnt[hand[i] % 13]++;
    if (hand[i] / 13 != hand[0] / 13) flush = false;
  }
  for (int r = 0; r < 13; r++) {
    if (cnt[r] == 2) { pairs++; if (r >= 9) high = 1; }
    if (cnt[r] == 3) trips = 1;
    if (cnt[r] == 4) quads = 1;
  }
  int straight_at = -1;
  for (int s = 0; s <= 8; s++) {
    int k = 0;
    while (k < 5 && cnt[s + k] == 1) k++;
    if (k == 5) straight_at = s;
  }
  if (cnt[12] == 1 && cnt[0] == 1 && cnt[1] == 1 && cnt[2] == 1 && cnt[3] == 1) straight_at = 99;
  bool straight = straight_at >= 0;
  if (straight && flush) return straight_at == 8 ? 9 : 8;
  if (quads) return 7;
  if (trips && pairs) return 6;
  if (flush) return 5;
  if (straight) return 4;
  if (trips) return 3;
  if (pairs == 2) return 2;
  return pairs == 1 && high ? 1 : 0;
}

static void update(void) {
  if (state == BET || state == DONE) {
    stake_keys(true);
    if (hit_ok() && (bet = take_bet())) {
      deck_shuffle();
      for (int i = 0; i < 5; i++) {
        hand[i] = deck_draw();
        held[i] = false;
        born[i] = (int)ticks + i * 3;
      }
      cur = 0;
      result = 0;
      state = HOLD;
    }
    return;
  }
  if (hit(eadk_key_left)) cur = (cur + 5) % 6;
  if (hit(eadk_key_right)) cur = (cur + 1) % 6;
  if (hit(eadk_key_ok) && cur < 5) held[cur] = !held[cur];
  else if (hit(eadk_key_exe) || (hit(eadk_key_ok) && cur == 5)) {
    int k = 0;
    for (int i = 0; i < 5; i++)
      if (!held[i]) {
        hand[i] = deck_draw();
        born[i] = (int)ticks + 3 * k++;
      }
    result = evaluate();
    won = bet * PAY[result];
    state = DONE;
    pay(won, bet);
    if (result >= 4) confetti(40);
  }
}

static void draw(void) {
  char buf[32];
  table_bg(RGB(25, 50, 150), DARK);
  frame(16, 26, 288, 82, 10, GOLD_D, DARK);
  for (int i = 1; i < 10; i++) {
    int k = 10 - i; /* du plus fort au plus faible */
    int col = (i - 1) / 5, row = (i - 1) % 5;
    int x = 24 + col * 142, y = 31 + row * 15;
    bool on = state == DONE && result == k;
    if (on && ((ticks / 4) & 1)) rect(x - 3, y, 134, 14, RED);
    text(x, y, k == 9 ? "Quinte royale" : (k == 1 ? "Valets +" : NAME[k]), &font_small, on ? WHITE : GOLD);
    s_int(buf, PAY[k]);
    text(x + 128 - text_w(buf, &font_small), y, buf, &font_small, WHITE);
  }
  for (int i = 0; i < 5; i++) {
    int x = 28 + i * 54, y = 126;
    if (state == BET) { draw_card(x, y, 0, true, CARD_W); continue; }
    if (state == HOLD && cur == i) {
      y -= 4;
      rrect(x - 3, y - 3, CARD_W + 6, CARD_H + 6, 8, (ticks / 5) & 1 ? WHITE : GOLD);
    }
    if (held[i]) glow(x + 20, y + 28, 36, GOLD, 120);
    int age = (int)ticks - born[i];
    if (age < 0) draw_card(x, y, 0, true, CARD_W);
    else if (age < 8) draw_card(x, y, hand[i], age < 4, CARD_W * (age < 4 ? 4 - age : age - 4) / 4);
    else draw_card(x, y, hand[i], false, CARD_W);
    if (held[i]) {
      rrect(x - 1, 186, 42, 14, 6, GOLD);
      text_c(x + 20, 186, "GARDE", &font_small, BLACK);
    }
  }
  if (state == HOLD) {
    button(240, 202, 100, "TIRER", GREEN, cur == 5);
    text(8, 206, "OK : garder une carte", &font_small, WHITE);
    hints("OK : garder  EXE : tirer");
  } else {
    if (state == DONE) {
      text_sh(160, 109, NAME[result], &font_big, result ? GOLD : GREY);
    } else text_sh(160, 109, "VIDÉO POKER", &font_big, GOLD);
    stake_badge(6, 202);
    button(226, 202, 140, "OK : DISTRIBUER", BLUE, true);
    hints("OK : jouer  haut/bas : mise  Retour");
  }
}

static bool leave(void) { return state != HOLD; }
const game_t game_poker = {"Vidéo poker", RGB(40, 80, 220), enter, update, draw, leave};
