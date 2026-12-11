/* Éléments communs : jetons, mise, touches, effets, cartes. */
#ifndef CASINO_H
#define CASINO_H
#include "eadk.h"
#include "gfx.h"

typedef struct {
  const char *name;
  uint16_t color;
  void (*enter)(void);
  void (*update)(void);
  void (*draw)(void);
  /* Appelée sur Retour : renvoie false si une manche est en cours. */
  bool (*leave)(void);
} game_t;

extern const game_t game_crash, game_roulette, game_blackjack, game_slots,
    game_mines, game_plinko, game_poker, game_hilo,
    game_wheel, game_dice, game_coin, game_horses,
    game_keno, game_scratch, game_baccarat, game_tower, game_funky;

/* --- état global --- */
extern int32_t balance, shown_balance;
extern uint32_t ticks; /* images écoulées (~30 par seconde) */

/* --- touches --- */
extern uint64_t keys_down, keys_hit;
static inline bool hit(eadk_key_t k) { return (keys_hit >> k) & 1; }
static inline bool hit_ok(void) { return hit(eadk_key_ok) || hit(eadk_key_exe); }

int rnd(int n);

/* --- mise --- */
int32_t stake(void);            /* mise choisie, limitée au solde */
void stake_keys(bool arrows);   /* +/- (et haut/bas si arrows) changent la mise */
int32_t take_bet(void);         /* débite la mise ; 0 si plus de jetons */
bool take_amount(int32_t a);
void pay(int32_t amount, int32_t bet); /* crédite et lance les effets */

/* --- effets --- */
void toast(const char *msg);
void banner(const char *title, int32_t amount, int frames);
void shake(int frames);
void burst(int x, int y, int n, uint16_t color, int speed); /* color 0 = multicolore */
void confetti(int n);
void coins(int n);
void fx_reset(void);
void fx_update(void);
void fx_draw(void);
void fx_shake_offset(int *x, int *y);

/* --- habillage --- */
void table_bg(uint16_t center, uint16_t edge);
void rays(int cx, int cy, int len, uint16_t color, int alpha);
void chip(int x, int y, int r, uint16_t color); /* jeton */
void slot_symbol(int s, int x, int y);          /* 0..5 : cerise, citron, cloche, étoile, diamant, 7 */
void hud(const char *title, uint16_t color);
void hints(const char *s);
void stake_badge(int x, int y);
void button(int cx, int y, int w, const char *label, uint16_t color, bool active);

/* --- cartes : 0..51, rang = c % 13 (0 = deux ... 12 = as), couleur = c / 13 --- */
#define CARD_W 40
#define CARD_H 56
void deck_shuffle(void);
int deck_draw(void);
void draw_card(int x, int y, int card, bool hidden, int width);
#endif
