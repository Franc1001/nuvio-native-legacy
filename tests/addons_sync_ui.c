#include "addonsui.h"
#include "ilha.h"
#include "fontefalha.h"
#include <string.h>
#include <assert.h>
#include <stdio.h>
static int total, logada, ocupado, pedidos, avisos, trocas, flags[128], saveFail, reapplied;
const char *addons_base(int i) { static char b[64]; snprintf(b,sizeof b,"addon-%d",i); return b; }
void fontefalha_addon_chave(const char *b,char *k,unsigned n) { snprintf(k,n,"%s",b); }
int fontefalha_addon_ao_vivo(const char *k) { int i; assert(sscanf(k,"addon-%d",&i)==1); return flags[i]; }
int fontefalha_addon_definir_ao_vivo(const char *k,int on) {
  int i; assert(sscanf(k,"addon-%d",&i)==1); if(saveFail) return 0; flags[i]=on; return 1;
}
void stream_filtro_atualizar(void) { reapplied++; }

int addons_n(void) { return total; }
void addons_sondar_manifestos(void) {}
int addons_alternar(int i) { assert(i >= 0 && i < total); trocas++; return 1; }
// Fork: "Adicionar addon por URL" (addonsmanual.c e o teclado sao dubles).
#include "addonsmanual.h"
#include "teclado.h"
static int tecAberto, tecRes, adicionados, removidos, manualIdx = -1, manualAtivo = -1;
static char tecTexto[256];
static int semConta;
int login_sem_conta(void) { return semConta; }
int addonsmanual_adicionar(const char *t) { assert(!strcmp(t, "torrentio.strem.fun")); adicionados++; total++; return ADDM_OK; }
int addonsmanual_e(const char *b) { int i; return sscanf(b, "addon-%d", &i) == 1 && i == manualIdx; }
int addonsmanual_remover(const char *b) { assert(addonsmanual_e(b)); removidos++; return 1; }
void addonsmanual_ativo(const char *b, int on) { assert(addonsmanual_e(b)); manualAtivo = on; }
void teclado_contexto(const char *k) { (void)k; }
void teclado_abrir_com(const char *t, const char *d, int m, const char *a, const char *i) {
  (void)t; (void)d; (void)a; (void)i; assert(m == TECLADO_LONGO); tecAberto = 1; tecRes = TECLADO_NADA;
}
void teclado_evento(const SDL_Event *e) {
  if (e->type == SDL_KEYDOWN && e->key.keysym.sym == SDLK_RETURN) { snprintf(tecTexto, sizeof tecTexto, "torrentio.strem.fun"); tecRes = TECLADO_PRONTO; }
  if (e->type == SDL_KEYDOWN && e->key.keysym.sym == SDLK_ESCAPE) tecRes = TECLADO_CANCELOU;
}
void teclado_atualizar(float dt, Uint32 agora) { (void)dt; (void)agora; }
int teclado_resultado(void) { int r = tecRes; tecRes = TECLADO_NADA; if (r) tecAberto = 0; return r; }
const char *teclado_texto(void) { return tecTexto; }
void teclado_desenhar(Uint32 agora) { (void)agora; }
void ajustes_desenhar_addons(int foco) { (void)foco; }
void sync_sujar_addons(const char *u) { (void)u; }
int sessao_logada(void) { return logada; }
int sync_manual_addons_rodando(void) { return ocupado; }
int sync_manual_addons(void) { pedidos++; ocupado = 1; return 1; }
const char *i18n(const char *s) { return s; }
void ilha_avisar(const char *k, int t, const char *i, const char *s, unsigned ms, int tecla) {
  (void)k; (void)t; (void)i; (void)s; (void)ms; (void)tecla; avisos++;
}
static void tecla(SDL_Keycode k) {
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; addonsui_evento(&e);
}
int main(void) {
  // Empty list still offers sync; signed out explains, signed in requests once.
  addonsui_abrir(); tecla(SDLK_RETURN); assert(avisos == 1 && !pedidos);
  logada = 1; tecla(SDLK_RETURN); tecla(SDLK_RETURN); assert(pedidos == 1);
  for (int n = 2; n <= 128; n += 126) {
    total = n; ocupado = 0; addonsui_abrir();
    tecla(SDLK_RETURN); assert(trocas > 0 && pedidos == (n == 2 ? 1 : 2));
    addonsui_ponteiro(n, 0); assert(addonsui_foco() == n);
    tecla(SDLK_KP_ENTER); assert(pedidos == (n == 2 ? 2 : 3));
    addonsui_abrir();
    for (int i = 0; i < n + 4; i++) tecla(SDLK_DOWN);
    assert(addonsui_foco() == n + 2);
    tecla(SDLK_UP); assert(addonsui_foco() == n + 1);
    tecla(SDLK_UP); assert(addonsui_foco() == n);
    tecla(SDLK_DOWN); tecla(SDLK_RETURN);
    assert(addonsui_ao_vivo() && addonsui_foco() == 0);
    int old = trocas, oldPedidos = pedidos;
    addonsui_ponteiro(n-1,0); tecla(SDLK_RETURN);
    assert(flags[n-1] && reapplied > 0 && trocas == old && pedidos == oldPedidos);
    saveFail = 1; tecla(SDLK_RETURN); assert(flags[n-1]); saveFail = 0;
    tecla(SDLK_RETURN); assert(!flags[n-1]);
    tecla(SDLK_DOWN); assert(addonsui_foco() == n-1);
    tecla(SDLK_ESCAPE); assert(!addonsui_ao_vivo() && addonsui_foco() == n+1);
    addonsui_abrir(); assert(!addonsui_ao_vivo());
  }
  // Fork: a linha "Adicionar addon por URL" abre o teclado; as teclas vao para
  // ele; o OK instala e leva o foco ao novo addon. Esc fecha sem instalar.
  total = 3; addonsui_abrir();
  addonsui_ponteiro(5, 0); assert(addonsui_foco() == 5);
  tecla(SDLK_RETURN); assert(tecAberto && addonsui_digitando());
  tecla(SDLK_ESCAPE); addonsui_atualizar(0.016f, 0); assert(!addonsui_digitando() && !adicionados);
  tecla(SDLK_RETURN); assert(addonsui_digitando());
  tecla(SDLK_RETURN); assert(addonsui_digitando() && addonsui_foco() == 5);  // o OK foi do teclado
  addonsui_atualizar(0.016f, 0);
  assert(!addonsui_digitando() && adicionados == 1 && total == 4 && addonsui_foco() == 3);
  // Direita: so o adicionado a mao sai; o ligar/desligar dele fica guardado.
  manualIdx = 3;
  addonsui_ponteiro(0, 0); tecla(SDLK_RIGHT); assert(!removidos);
  addonsui_ponteiro(3, 0); tecla(SDLK_RETURN); assert(manualAtivo == 1);
  tecla(SDLK_RIGHT); assert(removidos == 1);
  // Fork sem conta: "Adicionar por URL" fica na linha n (no lugar de
  // "Sincronizar addons") e a lista acaba em "TV ao vivo" (n+1).
  semConta = 1; total = 2; { int antes = adicionados, ped = pedidos;
    addonsui_abrir();
    for (int i = 0; i < 6; i++) tecla(SDLK_DOWN);
    assert(addonsui_foco() == 3);
    tecla(SDLK_UP); assert(addonsui_foco() == 2);
    tecla(SDLK_RETURN); assert(addonsui_digitando() && pedidos == ped);
    tecla(SDLK_RETURN); addonsui_atualizar(0.016f, 0);
    assert(!addonsui_digitando() && adicionados == antes + 1); }
  semConta = 0;
  puts("addons_sync_ui: ok (manual add-on by URL: keyboard, install, toggle, remove)");
  puts("addons_sync_ui: ok (empty list, 128 addons, remote, pointer, busy)");
}
