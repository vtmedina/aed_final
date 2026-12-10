#ifndef INSTALACOES_H
#define INSTALACOES_H

#include "tipos.h"

/*
 * MÓDULO 1 - Registro de instalações.
 * Estrutura principal: TABELA HASH com encadeamento (busca por UC em O(1) médio),
 * com redimensionamento dinâmico (rehash reaproveita os nós).
 * Estrutura auxiliar: LISTA DUPLAMENTE ENCADEADA das instalações sem energia
 * (inserir/remover em O(1), contagem O(1), listagem O(k)).
 */
typedef struct {
    Instalacao **bucket;
    size_t cap;                   /* sempre potência de 2 */
    size_t n;
    Instalacao *sem_ini, *sem_fim;
    size_t n_sem;
} RegistroInstalacoes;

int  reg_init(RegistroInstalacoes *r);
void reg_destroy(RegistroInstalacoes *r);

/* 0 ok, -1 UC duplicada, -2 sem memória */
int  reg_cadastrar(RegistroInstalacoes *r, unsigned long long uc, const char *titular, TipoInstalacao tipo);
Instalacao *reg_buscar(const RegistroInstalacoes *r, unsigned long long uc);
/* 0 ok, -1 não existe */
int  reg_atualizar(RegistroInstalacoes *r, unsigned long long uc, const char *titular, TipoInstalacao tipo);
/* 0 ok, -1 não existe, -2 possui chamado ativo */
int  reg_remover(RegistroInstalacoes *r, unsigned long long uc);

void reg_marcar_sem_energia(RegistroInstalacoes *r, Instalacao *i);
void reg_marcar_com_energia(RegistroInstalacoes *r, Instalacao *i);

size_t reg_contar_sem_energia(const RegistroInstalacoes *r);
void reg_listar_sem_energia(const RegistroInstalacoes *r, size_t limite);
void reg_listar_tipo(const RegistroInstalacoes *r, TipoInstalacao tipo, size_t limite);

#endif
