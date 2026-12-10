#include "chamados.h"
#include <stdlib.h>
#include <string.h>

int urgencia_chamado(TipoChamado t, TipoInstalacao ti)
{
    if (t == CH_FIO_CAIDO) return 1;
    if (ti == INST_ESSENCIAL) return 2;
    return 3;
}

/* a deve sair antes de b? (menor urgência; empate -> chegou antes) */
int chamado_antes(const Chamado *a, const Chamado *b)
{
    if (a->urgencia != b->urgencia) return a->urgencia < b->urgencia;
    return a->id < b->id;
}

/* ---------- heap binário ---------- */
static void troca(Heap *h, size_t i, size_t j)
{
    Chamado *t = h->v[i];
    h->v[i] = h->v[j];
    h->v[j] = t;
    h->v[i]->heap_idx = (long)i;
    h->v[j]->heap_idx = (long)j;
}

static void subir(Heap *h, size_t i)
{
    while (i > 0) {
        size_t p = (i - 1) / 2;
        if (!chamado_antes(h->v[i], h->v[p])) break;
        troca(h, i, p);
        i = p;
    }
}

static void descer(Heap *h, size_t i)
{
    for (;;) {
        size_t l = 2 * i + 1, r = l + 1, m = i;
        if (l < h->n && chamado_antes(h->v[l], h->v[m])) m = l;
        if (r < h->n && chamado_antes(h->v[r], h->v[m])) m = r;
        if (m == i) break;
        troca(h, i, m);
        i = m;
    }
}

static int heap_inserir(Heap *h, Chamado *ch)
{
    if (h->n == h->cap) {
        size_t ncap = h->cap ? h->cap * 2 : 256;
        Chamado **nv = realloc(h->v, ncap * sizeof *nv);
        if (!nv) return -1;
        h->v = nv;
        h->cap = ncap;
    }
    h->v[h->n] = ch;
    ch->heap_idx = (long)h->n;
    h->n++;
    subir(h, h->n - 1);
    return 0;
}

static void heap_remover_em(Heap *h, size_t i)
{
    Chamado *rem = h->v[i];
    size_t ult = h->n - 1;
    if (i != ult) troca(h, i, ult);
    h->n--;
    rem->heap_idx = -1;
    if (i < h->n) { subir(h, i); descer(h, i); }
}

/* ---------- Central (dois heaps) ---------- */
int cc_init(CentralChamados *c)
{
    memset(c, 0, sizeof *c);
    c->prox_id = 1;
    return 0;
}

void cc_destroy(CentralChamados *c)
{
    for (int t = 0; t < EQ_NUM_TIPOS; t++) {
        for (size_t i = 0; i < c->h[t].n; i++) free(c->h[t].v[i]);
        free(c->h[t].v);
    }
    memset(c, 0, sizeof *c);
}

Chamado *chamado_novo(CentralChamados *c, unsigned long long uc, TipoChamado tipo, int urgencia)
{
    Chamado *ch = calloc(1, sizeof *ch);
    if (!ch) return NULL;
    ch->id = c->prox_id++;
    ch->uc = uc;
    ch->tipo = tipo;
    ch->urgencia = urgencia;
    ch->status = CH_ABERTO;
    ch->heap_idx = -1;
    return ch;
}

int cc_inserir(CentralChamados *c, Chamado *ch)
{
    return heap_inserir(&c->h[tipo_equipe_necessaria(ch->tipo)], ch);
}

Chamado *cc_proximo_tipo(const CentralChamados *c, TipoEquipe te)
{
    return c->h[te].n ? c->h[te].v[0] : NULL;
}

Chamado *cc_proximo(const CentralChamados *c)
{
    Chamado *melhor = NULL;
    for (int t = 0; t < EQ_NUM_TIPOS; t++) {
        Chamado *x = cc_proximo_tipo(c, (TipoEquipe)t);
        if (x && (!melhor || chamado_antes(x, melhor))) melhor = x;
    }
    return melhor;
}

Chamado *cc_extrair_tipo(CentralChamados *c, TipoEquipe te)
{
    Heap *h = &c->h[te];
    if (!h->n) return NULL;
    Chamado *ch = h->v[0];
    heap_remover_em(h, 0);
    return ch;
}

void cc_remover(CentralChamados *c, Chamado *ch)
{
    Heap *h = &c->h[tipo_equipe_necessaria(ch->tipo)];
    if (ch->heap_idx < 0 || (size_t)ch->heap_idx >= h->n) return;
    heap_remover_em(h, (size_t)ch->heap_idx);
}

/* Altera tipo/urgência de um chamado pendente e o recoloca no heap certo
 * (o tipo novo pode exigir outro tipo de equipe). Mesmo nó, só ponteiros mudam. */
int cc_promover(CentralChamados *c, Chamado *ch, TipoChamado novo_tipo, int nova_urgencia)
{
    cc_remover(c, ch);
    ch->tipo = novo_tipo;
    ch->urgencia = nova_urgencia;
    return cc_inserir(c, ch);
}

size_t cc_tamanho(const CentralChamados *c)
{
    size_t n = 0;
    for (int t = 0; t < EQ_NUM_TIPOS; t++) n += c->h[t].n;
    return n;
}

static int cmp_ptr(const void *a, const void *b)
{
    const Chamado *x = *(Chamado *const *)a, *y = *(Chamado *const *)b;
    return chamado_antes(x, y) ? -1 : (chamado_antes(y, x) ? 1 : 0);
}

/* Lista em ordem de atendimento sem alterar os heaps: ordena uma cópia do
 * vetor de PONTEIROS (os chamados em si não são copiados). */
void cc_listar(const CentralChamados *c, size_t limite)
{
    size_t total = cc_tamanho(c), k = 0;
    if (!total) { printf("  Nenhum chamado pendente.\n"); return; }
    Chamado **tmp = malloc(total * sizeof *tmp);
    if (!tmp) { printf("Erro: sem memória para listar.\n"); return; }
    for (int t = 0; t < EQ_NUM_TIPOS; t++) {
        memcpy(tmp + k, c->h[t].v, c->h[t].n * sizeof *tmp);
        k += c->h[t].n;
    }
    qsort(tmp, total, sizeof *tmp, cmp_ptr);
    for (size_t i = 0; i < total; i++) {
        if (limite && i >= limite) { printf("  ... (exibindo %zu de %zu)\n", i, total); break; }
        imprimir_chamado(tmp[i]);
    }
    free(tmp);
}
