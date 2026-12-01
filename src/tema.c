#include "tema.h"
#include "ajustes.h"
#include <math.h>

#define H(x) { ((x) >> 16 & 255) / 255.0f, ((x) >> 8 & 255) / 255.0f, ((x) & 255) / 255.0f }
// fundo (no cinza 0,051) e superficie (no cinza 0,30), na ordem de V_TEMA_FUNDO.
static const float BASE[TEMA_N][3] = {
  { 0.051f, 0.051f, 0.051f }, H(0x000000), H(0x040A1C), H(0x0D0616), H(0x03100B), H(0x120B07), H(0x150509),
};
static const float SUP[TEMA_N][3] = {
  { 0.30f, 0.30f, 0.30f }, H(0x383838), H(0x2C3D6B), H(0x47305F), H(0x244A3B), H(0x4D3B2E), H(0x55222F),
};

int tema_atual(void) {
  int t = ajustes_tema_fundo();
  return t > 0 && t < TEMA_N ? t : 0;
}

void tema_fundo(float out[3]) {
  int t = tema_atual();
  out[0] = BASE[t][0]; out[1] = BASE[t][1]; out[2] = BASE[t][2];
}

void tema_amostra(int i, float fundo[3], float sup[3]) {
  if (i < 0 || i >= TEMA_N) i = 0;
  for (int k = 0; k < 3; k++) { fundo[k] = BASE[i][k]; sup[k] = SUP[i][k]; }
}

void tema_mapear(float *r, float *g, float *b) {
  int t = tema_atual();
  float mx, mn, s, v, w, m[3];
  if (!t) return;
  mx = *r > *g ? *r : *g; if (*b > mx) mx = *b;
  mn = *r < *g ? *r : *g; if (*b < mn) mn = *b;
  // A propria base do tema (o fundo ja pintado na cor dele) fica como esta.
  if (fabsf(*r - BASE[t][0]) < 0.004f && fabsf(*g - BASE[t][1]) < 0.004f && fabsf(*b - BASE[t][2]) < 0.004f) return;
  // Croma absoluto: ate 0,02 e cinza (o #0B0C0E frio do Frost tambem), de
  // 0,07 para cima e cor de verdade (acento, selo LIVE, arte) e nao muda.
  s = mx - mn;
  w = 1.0f - (s - 0.02f) / 0.05f;
  if (w <= 0.0f) return;
  if (w > 1.0f) w = 1.0f;
  v = (*r + *g + *b) / 3.0f;
  for (int k = 0; k < 3; k++) {
    if (v < 0.051f) m[k] = BASE[t][k] * (v / 0.051f);
    else if (v < 0.30f) m[k] = BASE[t][k] + (SUP[t][k] - BASE[t][k]) * ((v - 0.051f) / 0.249f);
    else m[k] = SUP[t][k] + (1.0f - SUP[t][k]) * ((v - 0.30f) / 0.70f);
  }
  *r = w * m[0] + (1.0f - w) * *r;
  *g = w * m[1] + (1.0f - w) * *g;
  *b = w * m[2] + (1.0f - w) * *b;
}
