/* Simulateur PC de l'API EADK.
 *   ./build/casino-sim                      fenêtre SDL2 (flèches, Entrée=OK, E=EXE, Échap=Retour,
 *                                           +/-, T=Toolbox, Suppr, Origine=Home)
 *   ./build/casino-sim --script "..." dir   sans fenêtre : joue des touches et enregistre des images
 * Script : mots séparés par des espaces — L R U D OK EXE BACK PLUS MINUS DEL TOOL,
 *          Wn = attendre n images, S:nom = capture nom.ppm */
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "eadk.h"

static uint16_t screen[240][320];
static const char *script, *outdir;
static uint64_t fake_ms;
static int wait_frames, release_next;
static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *tex;

void eadk_display_push_rect(eadk_rect_t r, const eadk_color_t *p) {
  if (r.x + r.width > 320 || r.y + r.height > 240) { fprintf(stderr, "hors écran\n"); abort(); }
  for (int j = 0; j < r.height; j++) memcpy(&screen[r.y + j][r.x], p + j * r.width, r.width * 2);
}
bool eadk_display_wait_for_vblank(void) { return true; }
uint32_t eadk_random(void) {
  static uint32_t s = 0;
  if (!s) s = script ? 12345 : (uint32_t)SDL_GetPerformanceCounter() | 1;
  s ^= s << 13; s ^= s >> 17; s ^= s << 5;
  return s;
}
uint64_t eadk_timing_millis(void) { return script ? fake_ms : SDL_GetTicks64(); }
void eadk_timing_msleep(uint32_t ms) { if (script) fake_ms += ms; else SDL_Delay(ms); }

static void save(const char *name) {
  char path[512];
  snprintf(path, sizeof path, "%s/%s.ppm", outdir, name);
  FILE *f = fopen(path, "wb");
  if (!f) { perror(path); exit(1); }
  fprintf(f, "P6\n320 240\n255\n");
  for (int y = 0; y < 240; y++)
    for (int x = 0; x < 320; x++) {
      uint16_t c = screen[y][x];
      fputc((c >> 11) * 255 / 31, f);
      fputc(((c >> 5) & 63) * 255 / 63, f);
      fputc((c & 31) * 255 / 31, f);
    }
  fclose(f);
}

static eadk_keyboard_state_t scripted(void) {
  static const struct { const char *n; int k; } K[] = {
      {"L", eadk_key_left}, {"R", eadk_key_right}, {"U", eadk_key_up}, {"D", eadk_key_down},
      {"OK", eadk_key_ok}, {"EXE", eadk_key_exe}, {"BACK", eadk_key_back}, {"PLUS", eadk_key_plus},
      {"MINUS", eadk_key_minus}, {"DEL", eadk_key_backspace}, {"TOOL", eadk_key_toolbox}};
  if (release_next) { release_next = 0; return 0; }
  if (wait_frames) { wait_frames--; return 0; }
  for (;;) {
    char w[64];
    int n = 0;
    if (sscanf(script, " %63s%n", w, &n) != 1) return 1ULL << eadk_key_home;
    script += n;
    if (w[0] == 'W') { wait_frames = atoi(w + 1); return 0; }
    if (!strncmp(w, "S:", 2)) { save(w + 2); continue; }
    for (unsigned i = 0; i < sizeof K / sizeof *K; i++)
      if (!strcmp(w, K[i].n)) { release_next = 1; return 1ULL << K[i].k; }
    fprintf(stderr, "mot inconnu : %s\n", w);
    exit(1);
  }
}

eadk_keyboard_state_t eadk_keyboard_scan(void) {
  if (script) return scripted();
  SDL_UpdateTexture(tex, NULL, screen, 320 * 2);
  SDL_RenderCopy(ren, tex, NULL, NULL);
  SDL_RenderPresent(ren);
  SDL_Event e;
  while (SDL_PollEvent(&e))
    if (e.type == SDL_QUIT) return 1ULL << eadk_key_home;
  const uint8_t *s = SDL_GetKeyboardState(NULL);
  uint64_t r = 0;
#define MAP(sc, key) if (s[sc]) r |= 1ULL << (key)
  MAP(SDL_SCANCODE_LEFT, eadk_key_left); MAP(SDL_SCANCODE_RIGHT, eadk_key_right);
  MAP(SDL_SCANCODE_UP, eadk_key_up); MAP(SDL_SCANCODE_DOWN, eadk_key_down);
  MAP(SDL_SCANCODE_RETURN, eadk_key_ok); MAP(SDL_SCANCODE_SPACE, eadk_key_ok);
  MAP(SDL_SCANCODE_E, eadk_key_exe); MAP(SDL_SCANCODE_ESCAPE, eadk_key_back);
  MAP(SDL_SCANCODE_KP_PLUS, eadk_key_plus); MAP(SDL_SCANCODE_EQUALS, eadk_key_plus);
  MAP(SDL_SCANCODE_KP_MINUS, eadk_key_minus); MAP(SDL_SCANCODE_MINUS, eadk_key_minus);
  MAP(SDL_SCANCODE_BACKSPACE, eadk_key_backspace); MAP(SDL_SCANCODE_T, eadk_key_toolbox);
  MAP(SDL_SCANCODE_HOME, eadk_key_home);
  return r;
}

int casino_main(int argc, char *argv[]);
int main(int argc, char **argv) {
  if (argc >= 4 && !strcmp(argv[1], "--script")) {
    script = argv[2];
    outdir = argv[3];
  } else {
    SDL_Init(SDL_INIT_VIDEO);
    win = SDL_CreateWindow("Casino Royal (simulateur)", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 720, 0);
    ren = SDL_CreateRenderer(win, -1, 0);
    tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, 320, 240);
  }
  casino_main(0, NULL);
  if (!script) SDL_Quit();
  return 0;
}
