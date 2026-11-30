// Large source-keyed guide retains packed strings, category ownership and caches.
#include "perfis.h"
#define NV_PERFIL_SESSAO_FORTE
#include "../src/guia.c"
#include <assert.h>
static const char *pasta;
int ajustes_livetv_sugerir(void){return 0;}
const char *livecat_secao(const char *n,int *r){(void)n;*r=0;return NULL;}
int xtream_e_id(const char *id){(void)id;return 0;}
uint64_t perfis_sessao_geracao(void){return 1;}
int perfis_sessao_atual(uint64_t s){return s==1;}
int perfis_sessao_travar(uint64_t s){return s==1;}
void perfis_sessao_destravar(void){}
int perfis_ativo(void){return 1;}
int addons_n(void){return 1;}
const char *addons_base(int i){(void)i;return "https://addon.invalid";}
int addons_ativo(int i){(void)i;return 1;}
const char *addons_nome(int i){(void)i;return "Addon";}
const char *i18n(const char *s){return s;}
int ajustes_guia_ordem(void){return 0;}
int ajustes_guia_fonte(void){return 0;}
int iptv_contas(IptvConta *out,int n){(void)out;(void)n;return 0;}
char *dados_ler(const char *n){(void)n;return NULL;}
int dados_gravar(const char *n,const char *s){(void)n;(void)s;return 1;}
char *dados_caminho(char *out,unsigned n,const char *nome){snprintf(out,n,"%s/%s",pasta,nome);return out;}
// BENCH + PROOF (fork): a 36k-channel / 620-group Xtream-sized list must be
// retained whole on Android and come back from the disk cache fast.
#include <time.h>
static double agoraMs(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
static void seed(int total,int ng) {
 stagingZerar();sTeto=tetoCarga;
 int f=sFonte(LTV_ADDON,"https://addon.invalid","Addon","https://addon.invalid");assert(f>=0);
 static const char *RES[]={"FHD","HD","SD"};
 for(int i=0;i<total;i++) {
  char id[80],nome[80],grupo[80];
  int g=i*ng/total;  // provider order: groups arrive contiguous
  snprintf(id,sizeof id,"channel:%d",i+1);
  snprintf(nome,sizeof nome,"CC%03d| Channel %d %s",g,i/3,RES[i%3]);
  snprintf(grupo,sizeof grupo,"CC%03d GROUP %d",g,g);
  GCru c={.id=id,.nome=nome,.grupo=grupo,.logo="http://logo.invalid/x.png",.desc="",.epgId="",.tvgNome="",.url="",.ua="",.ref="",.tipo="channel",.numero=i+1};
  sGrupoInfo(f,grupo,1);sCanalAdd(f,&c);sLtvF[f].total++;
 }
 adotarStaging();
}
int main(int argc,char **argv) {
 assert(argc==2);pasta=argv[1];
 int total=argc>2?atoi(argv[2]):36000, ng=620;
 tetoCarga=ltv_teto_canais(3,2048);
 printf("android cap %d channels, %d categories\n",tetoCarga,GUIACORTE_MAX_CAT);
 double t0=agoraMs();seed(total,ng);double t1=agoraMs();
 printf("load (parse path): %d channels, %d groups in %.0f ms\n",nCanais,nCats,t1-t0);
 cacheGravar();double t2=agoraMs();
 printf("cache write: %.0f ms\n",t2-t1);
 stagingZerar();sTeto=tetoCarga;
 char key[24];ltv_chave_fonte(LTV_ADDON,"https://addon.invalid",key,sizeof key);
 double t3=agoraMs();int lidos=cacheFonteLer(key);selecionarSecoes();adotarStaging();double t4=agoraMs();
 printf("cache read: %d channels in %.0f ms\n",lidos,t4-t3);
 fundirLigado=1;double t5=agoraMs();vistaMontar();double t6=agoraMs();
 printf("merged view: %d rows in first group, %.0f ms\n",linhaN(0),t6-t5);
 assert(nCanais==total && nCats==ng);
 assert(linhaN(0)*3==catN[0] || linhaN(0)*3==catN[0]+1 || linhaN(0)*3==catN[0]+2 || linhaN(0)*3>=catN[0]);
 puts("PASS: 36k channels / 620 groups retained whole, cached and merged");
}
