// Fork: addons adicionados a mao (src/addonsmanual.c) sobrevivem a
// sincronizacao com a conta. Reusa os dubles de tests/addonslista.c (rede,
// streams, sessao) e dubla o disco num buffer.
#define main addonslista_main
#include "addonslista.c"
#undef main
#include "addonsmanual.h"
#include <assert.h>

static char disco[8192]; static int temDisco;
char *dados_ler(const char *nome) {
  assert(!strcmp(nome, "addons-manuais-p1.txt"));
  return temDisco ? strdup(disco) : NULL;
}
int dados_gravar(const char *nome, const char *c) {
  assert(!strcmp(nome, "addons-manuais-p1.txt"));
  snprintf(disco, sizeof disco, "%s", c); temDisco = 1; return 1;
}

static int achar(const char *base) {
  for (int i = 0; i < addons_n(); i++) if (!strcmp(addons_base(i), base)) return i;
  return -1;
}

int main(void) {
  char u[2048];
  AddonRemoto conta[2];
  addonsmanual_iniciar();
  // Normalizacao do que se digita na TV.
  assert(addonsmanual_normalizar("  stremio://torrentio.strem.fun/manifest.json ", u, sizeof u));
  conferirTexto("stremio:// vira https", u, "https://torrentio.strem.fun/manifest.json");
  assert(addonsmanual_normalizar("torrentio.strem.fun", u, sizeof u));
  conferirTexto("sem esquema e sem manifest", u, "https://torrentio.strem.fun/manifest.json");
  assert(addonsmanual_normalizar("http://192.168.1.5:7000/abc/", u, sizeof u));
  conferirTexto("ip local com caminho", u, "http://192.168.1.5:7000/abc/manifest.json");
  conferir("sem ponto no host", addonsmanual_normalizar("torrentio", u, sizeof u), 0);
  conferir("esquema estranho", addonsmanual_normalizar("ftp://x.tv/manifest.json", u, sizeof u), 0);
  conferir("vazio", addonsmanual_normalizar("   ", u, sizeof u), 0);

  // Lista da conta com dois; um a mao entra no fim e fica no disco.
  memset(conta, 0, sizeof conta);
  snprintf(conta[0].nome, sizeof conta[0].nome, "Cinemeta");
  snprintf(conta[0].url, sizeof conta[0].url, "https://v3-cinemeta.strem.io/manifest.json"); conta[0].ativo = 1;
  snprintf(conta[1].nome, sizeof conta[1].nome, "OpenSubtitles");
  snprintf(conta[1].url, sizeof conta[1].url, "https://opensubtitles-v3.strem.io/manifest.json"); conta[1].ativo = 1;
  conferir("conta aplicada", addons_definir_lista(conta, 2), 1);
  conferir("dois da conta", addons_n(), 2);
  conferir("a mao entrou", addonsmanual_adicionar("torrentio.strem.fun/manifest.json"), ADDM_OK);
  conferir("tres na lista", addons_n(), 3);
  conferir("no disco", strstr(disco, "1\ttorrentio.strem.fun\thttps://torrentio.strem.fun/manifest.json\n") != NULL, 1);
  conferir("repetido recusado", addonsmanual_adicionar("https://torrentio.strem.fun/manifest.json"), ADDM_JA_TEM);
  conferir("da conta recusado", addonsmanual_adicionar("v3-cinemeta.strem.io"), ADDM_JA_TEM);
  conferir("invalido", addonsmanual_adicionar("nada"), ADDM_INVALIDA);
  { int i = achar("https://torrentio.strem.fun");
    conferir("achado pela base", i, 2);
    conferir("e a mao", addonsmanual_e(addons_base(i)), 1);
    conferir("cinemeta nao e a mao", addonsmanual_e(addons_base(0)), 0); }

  // A proxima sincronizacao traz a MESMA lista da conta: nada muda (a sonda
  // nao perde o que aprendeu) e o a mao continua.
  conferir("sync igual nao muda", addons_definir_lista(conta, 2), 0);
  conferir("continua com tres", addons_n(), 3);
  // A conta muda (tirou o OpenSubtitles): o a mao continua, no fim.
  conferir("sync diferente muda", addons_definir_lista(conta, 1), 1);
  conferir("dois agora", addons_n(), 2);
  conferir("a mao no fim", achar("https://torrentio.strem.fun"), 1);

  // Desligado guarda no disco e volta desligado depois de sair da conta.
  addonsmanual_ativo("https://torrentio.strem.fun", 0);
  conferir("desligado no disco", strstr(disco, "0\ttorrentio.strem.fun\t") != NULL, 1);
  addons_esquecer();
  conferir("sair da conta deixa so o a mao", addons_n(), 1);
  conferir("volta desligado", addons_ativo(0), 0);

  // Remover tira do disco e da lista.
  addons_definir_lista(conta, 2);
  conferir("removido", addonsmanual_remover("https://torrentio.strem.fun"), 1);
  conferir("lista sem ele", achar("https://torrentio.strem.fun"), -1);
  conferir("conta intacta", addons_n(), 2);
  conferir("disco vazio", disco[0] == 0, 1);

  if (falhas) { printf("%d falha(s)\n", falhas); return 1; }
  puts("addons_manual: ok (normaliza, entra no fim, sobrevive ao sync, desligado guardado, remove)");
  return 0;
}
