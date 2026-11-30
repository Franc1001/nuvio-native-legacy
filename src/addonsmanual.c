#include "addonsmanual.h"
#include "addonurl.h"
#include "dados.h"
#include "perfis.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Arquivo por perfil: uma linha por addon, "ativo<TAB>nome<TAB>url".
#define ADDM_MAX 32
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

static void arquivo(char *nome, size_t tam) {
  snprintf(nome, tam, "addons-manuais-p%d.txt", perfis_ativo());
}

static int ler(AddonRemoto *out, int max) {
  char nome[64], *b, *linha, *fim;
  int n = 0;
  arquivo(nome, sizeof nome);
  b = dados_ler(nome);
  if (!b) return 0;
  for (linha = b; *linha && n < max; linha = fim) {
    char *t1, *t2;
    fim = strchr(linha, '\n');
    if (fim) *fim++ = 0; else fim = linha + strlen(linha);
    t1 = strchr(linha, '\t'); if (!t1) continue; *t1++ = 0;
    t2 = strchr(t1, '\t'); if (!t2) continue; *t2++ = 0;
    if (!t2[0] || strlen(t2) >= sizeof out[n].url) continue;
    out[n].ativo = atoi(linha) ? 1 : 0;
    snprintf(out[n].nome, sizeof out[n].nome, "%s", t1);
    snprintf(out[n].url, sizeof out[n].url, "%s", t2);
    n++;
  }
  free(b);
  return n;
}

static int gravar(const AddonRemoto *l, int n) {
  char nome[64];
  size_t cap = 64 + (size_t)n * (sizeof l[0].nome + sizeof l[0].url + 8), u = 0;
  char *t = malloc(cap);
  int i, ok;
  if (!t) return 0;
  t[0] = 0;
  for (i = 0; i < n; i++)
    u += (size_t)snprintf(t + u, cap - u, "%d\t%s\t%s\n", l[i].ativo ? 1 : 0, l[i].nome, l[i].url);
  arquivo(nome, sizeof nome);
  ok = dados_gravar(nome, t);
  free(t);
  return ok;
}

static int achar(const AddonRemoto *l, int n, const char *url) {
  char a[NV_ADDON_URL_MAX], b[NV_ADDON_URL_MAX];
  int i;
  nv_addon_chave(url, a, sizeof a);
  if (!a[0]) return -1;
  for (i = 0; i < n; i++) { nv_addon_chave(l[i].url, b, sizeof b); if (!strcmp(a, b)) return i; }
  return -1;
}

int addonsmanual_lista(AddonRemoto *saida, int max) {
  int n;
  pthread_mutex_lock(&trava);
  n = ler(saida, max);
  pthread_mutex_unlock(&trava);
  return n;
}

void addonsmanual_iniciar(void) { addons_definir_extras(addonsmanual_lista); }

// "  stremio://torrentio.strem.fun/manifest.json " -> https://torrentio.strem.fun/manifest.json
// "torrentio.strem.fun" -> https://torrentio.strem.fun/manifest.json
int addonsmanual_normalizar(const char *texto, char *saida, unsigned tam) {
  const char *p = texto ? texto : "", *host;
  size_t k;
  char tmp[NV_ADDON_URL_MAX];
  if (!saida || !tam) return 0;
  saida[0] = 0;
  while (*p && isspace((unsigned char)*p)) p++;
  k = strlen(p);
  while (k && isspace((unsigned char)p[k - 1])) k--;
  if (!k || k + 32 >= sizeof tmp) return 0;
  if (k >= 10 && !strncmp(p, "stremio://", 10)) { snprintf(tmp, sizeof tmp, "https://%.*s", (int)(k - 10), p + 10); }
  else if (strstr(p, "://") && strstr(p, "://") < p + k) {
    if (strncmp(p, "http://", 7) && strncmp(p, "https://", 8)) return 0;
    snprintf(tmp, sizeof tmp, "%.*s", (int)k, p);
  } else snprintf(tmp, sizeof tmp, "https://%.*s", (int)k, p);
  host = strstr(tmp, "://") + 3;
  { size_t lh = strcspn(host, "/?#");
    if (!lh || (!memchr(host, '.', lh) && strncmp(host, "localhost", 9))) return 0;
    for (size_t i = 0; i < lh; i++) if (isspace((unsigned char)host[i])) return 0; }
  // Sem /manifest.json no fim: acrescenta (o resto do app espera a URL do manifesto).
  { size_t lt = strlen(tmp);
    char *q = strchr(host, '?');
    if (!q && (lt < 14 || strcmp(tmp + lt - 14, "/manifest.json"))) {
      while (lt && tmp[lt - 1] == '/') tmp[--lt] = 0;
      if (lt + 15 >= sizeof tmp) return 0;
      strcat(tmp, "/manifest.json");
    } }
  if (strlen(tmp) >= tam || strlen(tmp) >= NV_ADDON_URL_MAX) return 0;
  snprintf(saida, tam, "%s", tmp);
  return 1;
}

int addonsmanual_adicionar(const char *texto) {
  static AddonRemoto l[ADDM_MAX];
  char url[NV_ADDON_URL_MAX], nome[64];
  const char *h;
  int n, r;
  if (!addonsmanual_normalizar(texto, url, sizeof url)) return ADDM_INVALIDA;
  h = strstr(url, "://") + 3;
  snprintf(nome, sizeof nome, "%.*s", (int)strcspn(h, "/?#:"), h);
  // Ja na lista em uso (da conta ou a mao): nao guarda de novo.
  { static AddonRemoto atual[ADDONS_MAX];
    int k = addons_exportar(atual, ADDONS_MAX);
    if (achar(atual, k, url) >= 0) return ADDM_JA_TEM; }
  pthread_mutex_lock(&trava);
  n = ler(l, ADDM_MAX);
  if (achar(l, n, url) >= 0) { pthread_mutex_unlock(&trava); return ADDM_JA_TEM; }
  if (n >= ADDM_MAX) { pthread_mutex_unlock(&trava); return ADDM_CHEIA; }
  snprintf(l[n].nome, sizeof l[n].nome, "%s", nome);
  snprintf(l[n].url, sizeof l[n].url, "%s", url);
  l[n].ativo = 1;
  gravar(l, n + 1);
  pthread_mutex_unlock(&trava);
  r = addons_adicionar(nome, url);
  if (r) { printf("[addons] adicionado a mao: %s\n", nome); fflush(stdout); }
  return r ? ADDM_OK : ADDM_CHEIA;
}

int addonsmanual_e(const char *base) {
  static AddonRemoto l[ADDM_MAX];
  int n, r;
  if (!base || !base[0]) return 0;
  pthread_mutex_lock(&trava);
  n = ler(l, ADDM_MAX);
  r = achar(l, n, base) >= 0;
  pthread_mutex_unlock(&trava);
  return r;
}

void addonsmanual_ativo(const char *base, int ligado) {
  static AddonRemoto l[ADDM_MAX];
  int n, i;
  pthread_mutex_lock(&trava);
  n = ler(l, ADDM_MAX);
  i = achar(l, n, base);
  if (i >= 0 && l[i].ativo != (ligado ? 1 : 0)) { l[i].ativo = ligado ? 1 : 0; gravar(l, n); }
  pthread_mutex_unlock(&trava);
}

int addonsmanual_remover(const char *base) {
  static AddonRemoto l[ADDM_MAX], atual[ADDONS_MAX];
  char chave[NV_ADDON_URL_MAX], c2[NV_ADDON_URL_MAX];
  int n, i, k, m = 0;
  pthread_mutex_lock(&trava);
  n = ler(l, ADDM_MAX);
  i = achar(l, n, base);
  if (i < 0) { pthread_mutex_unlock(&trava); return 0; }
  memmove(&l[i], &l[i + 1], (size_t)(n - i - 1) * sizeof l[0]);
  gravar(l, n - 1);
  pthread_mutex_unlock(&trava);
  // A lista em uso sem ele. addons_definir_lista junta de novo os que ficaram.
  k = addons_exportar(atual, ADDONS_MAX);
  nv_addon_chave(base, chave, sizeof chave);
  for (i = 0; i < k; i++) {
    nv_addon_chave(atual[i].url, c2, sizeof c2);
    if (strcmp(chave, c2)) atual[m++] = atual[i];
  }
  if (m) addons_definir_lista(atual, m);
  else addons_esquecer();
  return 1;
}
