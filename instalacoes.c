#include "instalacoes.h"
#include <stdlib.h>
#include <string.h>

#define CAP_INICIAL 1024

static size_t indice(unsigned long long uc, size_t cap)
{
    unsigned long long h = uc * 0x9E3779B97F4A7C15ULL;  /* hash multiplicativo */
    h ^= h >> 32;
    return (size_t)(h & (cap - 1));
}

int reg_init(RegistroInstalacoes *r)
{
    memset(r, 0, sizeof *r);
    r->bucket = calloc(CAP_INICIAL, sizeof *r->bucket);
    if (!r->bucket) return -1;
    r->cap = CAP_INICIAL;
    return 0;
}

void reg_destroy(RegistroInstalacoes *r)
{
    for (size_t i = 0; i < r->cap; i++) {
        Instalacao *p = r->bucket[i];
        while (p) {
            Instalacao *prox = p->prox_hash;
            free(p);
            p = prox;
        }
    }
    free(r->bucket);
    memset(r, 0, sizeof *r);
}

/* Dobra a tabela religando os MESMOS nós (nenhuma instalação é copiada). */
static void redimensionar(RegistroInstalacoes *r)
{
    size_t ncap = r->cap * 2;
    Instalacao **nb = calloc(ncap, sizeof *nb);
    if (!nb) return;                       /* continua funcionando, só mais lento */
    for (size_t i = 0; i < r->cap; i++) {
        Instalacao *p = r->bucket[i];
        while (p) {
            Instalacao *prox = p->prox_hash;
            size_t j = indice(p->uc, ncap);
            p->prox_hash = nb[j];
            nb[j] = p;
            p = prox;
        }
    }
    free(r->bucket);
    r->bucket = nb;
    r->cap = ncap;
}

Instalacao *reg_buscar(const RegistroInstalacoes *r, unsigned long long uc)
{
    for (Instalacao *p = r->bucket[indice(uc, r->cap)]; p; p = p->prox_hash)
        if (p->uc == uc) return p;
    return NULL;
}

int reg_cadastrar(RegistroInstalacoes *r, unsigned long long uc, const char *titular, TipoInstalacao tipo)
{
    if (reg_buscar(r, uc)) return -1;
    if ((r->n + 1) * 4 > r->cap * 3) redimensionar(r);   /* fator de carga 0,75 */
    Instalacao *i = calloc(1, sizeof *i);
    if (!i) return -2;
    i->uc = uc;
    copiar_nome(i->titular, titular);
    i->tipo = tipo;
    i->status = ENERGIA_COM;
    size_t j = indice(uc, r->cap);
    i->prox_hash = r->bucket[j];
    r->bucket[j] = i;
    r->n++;
    return 0;
}

int reg_atualizar(RegistroInstalacoes *r, unsigned long long uc, const char *titular, TipoInstalacao tipo)
{
    Instalacao *i = reg_buscar(r, uc);
    if (!i) return -1;
    copiar_nome(i->titular, titular);
    i->tipo = tipo;
    return 0;
}

int reg_remover(RegistroInstalacoes *r, unsigned long long uc)
{
    Instalacao **pp = &r->bucket[indice(uc, r->cap)];
    while (*pp && (*pp)->uc != uc) pp = &(*pp)->prox_hash;
    if (!*pp) return -1;
    Instalacao *i = *pp;
    if (i->ativo) return -2;
    *pp = i->prox_hash;
    if (i->status == ENERGIA_SEM) reg_marcar_com_energia(r, i);  /* defesa: sai da lista */
    free(i);
    r->n--;
    return 0;
}

void reg_marcar_sem_energia(RegistroInstalacoes *r, Instalacao *i)
{
    if (i->status == ENERGIA_SEM) return;
    i->status = ENERGIA_SEM;
    i->sem_prox = NULL;
    i->sem_ant = r->sem_fim;
    if (r->sem_fim) r->sem_fim->sem_prox = i; else r->sem_ini = i;
    r->sem_fim = i;
    r->n_sem++;
}

void reg_marcar_com_energia(RegistroInstalacoes *r, Instalacao *i)
{
    if (i->status == ENERGIA_COM) return;
    i->status = ENERGIA_COM;
    if (i->sem_ant) i->sem_ant->sem_prox = i->sem_prox; else r->sem_ini = i->sem_prox;
    if (i->sem_prox) i->sem_prox->sem_ant = i->sem_ant; else r->sem_fim = i->sem_ant;
    i->sem_ant = i->sem_prox = NULL;
    r->n_sem--;
}

size_t reg_contar_sem_energia(const RegistroInstalacoes *r) { return r->n_sem; }

void reg_listar_sem_energia(const RegistroInstalacoes *r, size_t limite)
{
    size_t k = 0;
    for (const Instalacao *p = r->sem_ini; p; p = p->sem_prox) {
        if (limite && k >= limite) { printf("  ... (exibindo %zu de %zu)\n", k, r->n_sem); return; }
        imprimir_instalacao(p);
        k++;
    }
    if (k == 0) printf("  Nenhuma instalação sem energia.\n");
}

void reg_listar_tipo(const RegistroInstalacoes *r, TipoInstalacao tipo, size_t limite)
{
    size_t total = 0, mostradas = 0;
    for (size_t b = 0; b < r->cap; b++)
        for (const Instalacao *p = r->bucket[b]; p; p = p->prox_hash)
            if (p->tipo == tipo) {
                total++;
                if (!limite || mostradas < limite) { imprimir_instalacao(p); mostradas++; }
            }
    printf("  Total do tipo %s: %zu (exibidas: %zu)\n", str_tipo_inst(tipo), total, mostradas);
}
