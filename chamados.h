#ifndef CHAMADOS_H
#define CHAMADOS_H

#include "tipos.h"

/*
 * MÓDULO 2 - Central de chamados.
 * Estrutura: HEAP BINÁRIO (fila de prioridade) de ponteiros para Chamado.
 * Chave: (urgência, número de chegada). Inserir/extrair em O(log n), consultar
 * o próximo em O(1). Cada chamado guarda sua posição (heap_idx), permitindo
 * cancelar um chamado qualquer em O(log n) sem varrer a fila.
 *
 * A Central mantém DOIS heaps, um por tipo de equipe exigido (linha viva / rede).
 * Assim, faltar equipe de um tipo nunca bloqueia chamados do outro tipo, e o
 * "próximo chamado" global é o melhor entre os dois topos (O(1)).
 */
typedef struct {
    Chamado **v;
    size_t n, cap;
} Heap;

typedef struct {
    Heap h[EQ_NUM_TIPOS];
    unsigned long prox_id;
} CentralChamados;

int  cc_init(CentralChamados *c);
void cc_destroy(CentralChamados *c);          /* libera os chamados ainda pendentes */

int  urgencia_chamado(TipoChamado t, TipoInstalacao ti);
int  chamado_antes(const Chamado *a, const Chamado *b);
Chamado *chamado_novo(CentralChamados *c, unsigned long long uc, TipoChamado tipo, int urgencia);

int  cc_inserir(CentralChamados *c, Chamado *ch);       /* 0 ok, -1 sem memória */
Chamado *cc_proximo(const CentralChamados *c);          /* mais urgente de todos; não remove */
Chamado *cc_proximo_tipo(const CentralChamados *c, TipoEquipe te);
Chamado *cc_extrair_tipo(CentralChamados *c, TipoEquipe te);
void cc_remover(CentralChamados *c, Chamado *ch);       /* remove um chamado qualquer */
int  cc_promover(CentralChamados *c, Chamado *ch, TipoChamado novo_tipo, int nova_urgencia);
size_t cc_tamanho(const CentralChamados *c);
void cc_listar(const CentralChamados *c, size_t limite);

#endif
