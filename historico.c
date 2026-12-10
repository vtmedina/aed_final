#include "historico.h"
#include <stdlib.h>
#include <string.h>

void hist_init(Historico *h) { memset(h, 0, sizeof *h); }

void hist_destroy(Historico *h)
{
    Chamado *c = h->ini;
    while (c) {
        Chamado *prox = c->hist_prox;
        free(c);
        c = prox;
    }
    memset(h, 0, sizeof *h);
}

void hist_registrar(Historico *h, Chamado *ch)
{
    ch->hist_prox = NULL;
    ch->hist_ant = h->fim;
    if (h->fim) h->fim->hist_prox = ch; else { h->ini = ch; h->pagina = ch; h->num_pagina = 0; }
    h->fim = ch;
    h->n++;
}

void hist_mostrar_pagina(Historico *h)
{
    if (!h->ini) { printf("  Histórico vazio.\n"); return; }
    size_t total = (h->n + TAM_PAGINA - 1) / TAM_PAGINA;
    printf("--- Histórico: página %zu de %zu (%zu chamados) ---\n", h->num_pagina + 1, total, h->n);
    Chamado *p = h->pagina;
    for (int i = 0; i < TAM_PAGINA && p; i++, p = p->hist_prox) imprimir_chamado(p);
}

void hist_proxima(Historico *h)
{
    if (!h->ini) { printf("  Histórico vazio.\n"); return; }
    Chamado *p = h->pagina;
    for (int i = 0; i < TAM_PAGINA && p; i++) p = p->hist_prox;
    if (!p) { printf("  Já está na última página.\n"); return; }
    h->pagina = p;
    h->num_pagina++;
}

void hist_anterior(Historico *h)
{
    if (!h->ini) { printf("  Histórico vazio.\n"); return; }
    if (h->num_pagina == 0) { printf("  Já está na primeira página.\n"); return; }
    Chamado *p = h->pagina;
    for (int i = 0; i < TAM_PAGINA && p->hist_ant; i++) p = p->hist_ant;
    h->pagina = p;
    h->num_pagina--;
}

void hist_inicio(Historico *h)
{
    h->pagina = h->ini;
    h->num_pagina = 0;
}

typedef int (*Predicado)(const Chamado *, const void *);

static void listar_se(const Historico *h, Predicado pred, const void *arg)
{
    size_t k = 0;
    for (const Chamado *c = h->ini; c; c = c->hist_prox)
        if (pred(c, arg)) { imprimir_chamado(c); k++; }
    printf("  Total encontrado: %zu\n", k);
}

static int p_equipe(const Chamado *c, const void *a) { return strcmp(c->equipe, (const char *)a) == 0; }
static int p_inst(const Chamado *c, const void *a) { return c->uc == *(const unsigned long long *)a; }
static int p_cancel(const Chamado *c, const void *a) { (void)a; return c->status == CH_CANCELADO; }
static int p_tipo(const Chamado *c, const void *a) { return c->tipo == *(const TipoChamado *)a; }

void hist_por_equipe(const Historico *h, const char *nome) { listar_se(h, p_equipe, nome); }
void hist_por_instalacao(const Historico *h, unsigned long long uc) { listar_se(h, p_inst, &uc); }
void hist_cancelados(const Historico *h) { listar_se(h, p_cancel, NULL); }
void hist_por_tipo(const Historico *h, TipoChamado tipo) { listar_se(h, p_tipo, &tipo); }
