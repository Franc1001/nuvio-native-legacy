// TEMA DE CORES (fork, Ajustes > Aparencia > "Tema de cores"). Troca o fundo e
// os paineis cinza do app inteiro por uma familia de cor: Grafite (o de
// sempre), Preto OLED, Azul meia-noite, Berinjela, Floresta, Cafe e Vinho.
//
// COMO: o fundo base (nv_cor_fundo_viva, corviva.c) passa a ser o do tema, e
// toda cor CINZA que chega ao uCor dos desenhos de superficie (gfx_rect: cor
// lisa, anel, texto, linha) e o scrim do vidro passam por tema_mapear, a mesma
// rampa cinza -> tema das previas (fundo 0,051 -> base, 0,30 -> superficie,
// branco fica branco). Cor saturada (acento, LIVE, posteres) nao muda.
// O acento, o vidro e o fundo (Arte/Frost) continuam como estao.
#ifndef NV_TEMA_H
#define NV_TEMA_H

#define TEMA_N 7

// Indice do tema em uso (0 = Grafite, identidade).
int  tema_atual(void);
// A cor do fundo do tema (Grafite = 0,051 cinza).
void tema_fundo(float out[3]);
// Remapeia uma cor (0..1) cinza para a familia do tema; no Grafite nao mexe.
void tema_mapear(float *r, float *g, float *b);
// As duas cores de amostra (fundo e superficie) do tema i, para a previa.
void tema_amostra(int i, float fundo[3], float sup[3]);

#endif
