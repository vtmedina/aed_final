#ifndef HISTORICO_H
#define HISTORICO_H

#include "tipos.h"

#define TAM_PAGINA 5

/*
 * MÓDULO 4 - Histórico.
 * Estrutura: LISTA DUPLAMENTE ENCADEADA com ponteiro para o fim. Inserir no
 * fim é O(1) (ordem cronológica de encerramento) e o cursor da página pode
 * avançar e RETROCEDER em passos de 5 nós, sem índices nem cópias.
 */
typedef struct {
    Chamado *ini, *fim;
    size_t n;
    Chamado *pagina;              /* primeiro chamado da página atual */
    size_t num_pagina;            /* 0-based */
} Historico;

void hist_init(Historico *h);
void hist_destroy(Historico *h);
void hist_registrar(Historico *h, Chamado *ch);

void hist_mostrar_pagina(Historico *h);
void hist_proxima(Historico *h);
void hist_anterior(Historico *h);
void hist_inicio(Historico *h);

void hist_por_equipe(const Historico *h, const char *nome);
void hist_por_instalacao(const Historico *h, unsigned long long uc);
void hist_cancelados(const Historico *h);
void hist_por_tipo(const Historico *h, TipoChamado tipo);

#endif
