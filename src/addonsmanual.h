#ifndef ADDONSMANUAL_H
#define ADDONSMANUAL_H
// ADDONS ADICIONADOS A MAO (fork): a pessoa digita a URL do manifesto em
// Ajustes > Addons. Ficam num arquivo DESTA TV, por perfil, fora da conta
// Nuvio, e entram no fim de toda lista que chegar (addons_definir_extras):
// a sincronizacao com a conta nao os apaga.
#include "addons.h"

// Liga o modulo a addons.c. Chamar antes de addons_carregar.
void addonsmanual_iniciar(void);
// A lista guardada do perfil ativo (nome = host ate o manifesto dizer).
int  addonsmanual_lista(AddonRemoto *saida, int max);
// Normaliza o texto digitado ("stremio://", sem esquema, espacos) e instala.
enum { ADDM_OK = 1, ADDM_INVALIDA = 0, ADDM_JA_TEM = -1, ADDM_CHEIA = -2 };
int  addonsmanual_adicionar(const char *texto);
// O addon com esta base foi adicionado a mao?
int  addonsmanual_e(const char *base);
// Tira da lista guardada e da lista em uso.
int  addonsmanual_remover(const char *base);
// Guarda o ligado/desligado de um addon a mao (o sync nao guarda os que a
// conta nao tem).
void addonsmanual_ativo(const char *base, int ligado);
// Usada pelo teste: o texto digitado como fica guardado ("" = invalido).
int  addonsmanual_normalizar(const char *texto, char *saida, unsigned tam);
#endif
