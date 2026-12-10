#ifndef EQUIPES_H
#define EQUIPES_H

#include "tipos.h"

/*
 * MÓDULO 3 - Equipes e despacho.
 * - LISTA ENCADEADA de cadastro (poucas equipes: busca por nome O(n) é aceitável
 *   e a listagem mantém a ordem de cadastro).
 * - FILA (FIFO) de equipes disponíveis, UMA POR TIPO de equipe: a equipe que
 *   está livre há mais tempo fica na frente; ao terminar um serviço ela entra no
 *   fim. Reservar e liberar são O(1).
 */
typedef struct {
    Equipe *ini, *fim;
    size_t n;
} Fila;

typedef struct {
    Equipe *ini, *fim;            /* lista de cadastro */
    size_t total;
    Fila disp[EQ_NUM_TIPOS];      /* filas de disponíveis */
} RegistroEquipes;

void eqr_init(RegistroEquipes *r);
void eqr_destroy(RegistroEquipes *r);   /* libera equipes e o chamado que cada uma atende */

/* 0 ok, -1 nome duplicado, -2 sem memória, -3 nome vazio */
int  eqr_cadastrar(RegistroEquipes *r, const char *nome, TipoEquipe tipo);
Equipe *eqr_buscar(const RegistroEquipes *r, const char *nome);

Equipe *eqr_reservar(RegistroEquipes *r, TipoEquipe tipo);   /* tira da frente da fila */
void eqr_liberar(RegistroEquipes *r, Equipe *e);             /* põe no fim da fila */

void eqr_listar(const RegistroEquipes *r);
void eqr_listar_disponiveis(const RegistroEquipes *r);
void eqr_listar_em_atendimento(const RegistroEquipes *r);

#endif
