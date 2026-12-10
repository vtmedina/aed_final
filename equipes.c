#include "equipes.h"
#include <stdlib.h>
#include <string.h>

static void fila_entra(Fila *f, Equipe *e)
{
    e->prox_fila = NULL;
    if (f->fim) f->fim->prox_fila = e; else f->ini = e;
    f->fim = e;
    f->n++;
}

static Equipe *fila_sai(Fila *f)
{
    Equipe *e = f->ini;
    if (!e) return NULL;
    f->ini = e->prox_fila;
    if (!f->ini) f->fim = NULL;
    e->prox_fila = NULL;
    f->n--;
    return e;
}

void eqr_init(RegistroEquipes *r) { memset(r, 0, sizeof *r); }

void eqr_destroy(RegistroEquipes *r)
{
    Equipe *e = r->ini;
    while (e) {
        Equipe *prox = e->prox_cadastro;
        free(e->chamado);          /* chamado em atendimento pertence à equipe */
        free(e);
        e = prox;
    }
    memset(r, 0, sizeof *r);
}

Equipe *eqr_buscar(const RegistroEquipes *r, const char *nome)
{
    for (Equipe *e = r->ini; e; e = e->prox_cadastro)
        if (strcmp(e->nome, nome) == 0) return e;
    return NULL;
}

int eqr_cadastrar(RegistroEquipes *r, const char *nome, TipoEquipe tipo)
{
    if (!nome[0]) return -3;
    if (eqr_buscar(r, nome)) return -1;
    Equipe *e = calloc(1, sizeof *e);
    if (!e) return -2;
    copiar_nome(e->nome, nome);
    e->tipo = tipo;
    e->status = EQ_DISPONIVEL;
    if (r->fim) r->fim->prox_cadastro = e; else r->ini = e;
    r->fim = e;
    r->total++;
    fila_entra(&r->disp[tipo], e);
    return 0;
}

Equipe *eqr_reservar(RegistroEquipes *r, TipoEquipe tipo) { return fila_sai(&r->disp[tipo]); }
void eqr_liberar(RegistroEquipes *r, Equipe *e) { fila_entra(&r->disp[e->tipo], e); }

void eqr_listar(const RegistroEquipes *r)
{
    if (!r->total) { printf("  Nenhuma equipe cadastrada.\n"); return; }
    for (const Equipe *e = r->ini; e; e = e->prox_cadastro) imprimir_equipe(e);
}

void eqr_listar_disponiveis(const RegistroEquipes *r)
{
    size_t k = 0;
    for (int t = 0; t < EQ_NUM_TIPOS; t++)
        for (const Equipe *e = r->disp[t].ini; e; e = e->prox_fila) { imprimir_equipe(e); k++; }
    if (!k) printf("  Nenhuma equipe disponível.\n");
    else printf("  (em ordem de preferência dentro de cada tipo)\n");
}

void eqr_listar_em_atendimento(const RegistroEquipes *r)
{
    size_t k = 0;
    for (const Equipe *e = r->ini; e; e = e->prox_cadastro)
        if (e->status == EQ_EM_ATENDIMENTO) { imprimir_equipe(e); k++; }
    if (!k) printf("  Nenhuma equipe em atendimento.\n");
}
