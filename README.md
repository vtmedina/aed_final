# Operação Temporal – Central de Despacho da Rede Elétrica

Projeto final de AED 1 em C (gcc, `-Wall -Wextra`).

## Compilar e executar

```bash
make                 # gera ./central e ./gerador
make demo            # roda exemplo.txt (cenário pequeno, escrito à mão)
make teste           # gera 2.000 instalações/6 equipes/300 ligações e executa
make estresse        # 2 milhões de instalações, 50 equipes, 200 mil ligações
make memcheck        # valgrind (se instalado)
make clean
```

Uso direto:

```bash
./central                      # modo interativo (digite "ajuda")
./central < cenario.txt        # executa um arquivo de comandos
./central -q < cenario.txt     # idem, suprimindo mensagens informativas
./gerador <instalacoes> <equipes> <chamados> [semente] > cenario.txt
```

A interação é por **comandos de texto** (teclado ou arquivo). Nomes com espaço vão entre aspas:
`equipe_add "Equipe 07" linha_viva`. Digite `ajuda` para a lista completa.

| Fase | Comandos principais |
|---|---|
| Cadastro | `inst_add`, `inst_upd`, `inst_del`, `inst_get`, `equipe_add`, `equipe_get`, `equipe_list` |
| Abertura (atendente) | `chamado_abrir <uc> <fio\|poste\|transformador\|falta>`, `chamado_cancelar <uc>`, `chamado_proximo`, `chamado_pend` |
| Atendimento (coordenador) | `despachar`, `despachar_todos`, `equipe_atend`, `equipe_disp`, `equipe_da_inst <uc>`, `encerrar "<equipe>"` |
| Consultas | `inst_sem_energia`, `inst_contar_sem_energia`, `inst_tipo`, `hist_ver/prox/ant/inicio`, `cons_equipe`, `cons_inst`, `cons_cancelados`, `cons_tipo`, `resumo` |

## Organização do código

| Arquivo | Conteúdo |
|---|---|
| `tipos.h/.c` | Enums, structs das três entidades, conversões texto↔enum, impressão |
| `instalacoes.h/.c` | **Módulo 1** – tabela hash + lista de “sem energia” |
| `chamados.h/.c` | **Módulo 2** – heaps binários (Central de Chamados) |
| `equipes.h/.c` | **Módulo 3** – cadastro de equipes + filas de disponíveis |
| `historico.h/.c` | **Módulo 4** – lista duplamente encadeada + paginação |
| `central.h/.c` | Regras que cruzam módulos (abrir, cancelar, despachar, encerrar) |
| `main.c` | Interpretador de comandos |
| `gerador.c` | Gerador de cenários fictícios |

## Estruturas de dados e justificativas

Cinco estruturas implementadas pelo grupo: **tabela hash, heap binário, fila (FIFO), lista encadeada
e lista duplamente encadeada**.

**Módulo 1 – Tabela hash (encadeamento separado).** O requisito dominante é achar uma instalação
pela UC entre milhões. A hash dá busca/inserção/remoção em O(1) médio; uma árvore daria O(log n)
e um vetor/lista O(n). A tabela dobra de tamanho quando o fator de carga passa de 0,75 (rehash
religando os mesmos nós) e a UC duplicada é rejeitada na própria inserção.
*Auxiliar:* **lista duplamente encadeada** das instalações sem energia, pois o status muda a cada
abertura/encerramento: entrar e sair é O(1) (por isso é dupla), a contagem é um contador O(1) e a
listagem custa O(k), não O(milhões). A listagem por tipo percorre a tabela (O(n)); manter uma lista por
tipo foi considerado desnecessário porque a consulta é só “sugerida” e rara.

**Módulo 2 – Heap binário (fila de prioridade).** Durante o temporal chegam milhares de chamados e
sempre se quer o mais urgente: inserir e extrair em O(log n), espiar o próximo em O(1). Chave =
(urgência, nº de chegada), o que implementa “mais urgente primeiro, empate pelo mais antigo”.
Uma lista ordenada custaria O(n) por inserção; um vetor, O(n) por extração. Cada chamado guarda
`heap_idx`, o que permite **cancelar** qualquer chamado em O(log n) sem varrer a fila.
A Central usa **um heap por tipo de equipe exigido** (ver decisões). Chamado duplicado é evitado em
O(1): a instalação aponta para seu chamado ativo (`inst->ativo`).

**Módulo 3 – Fila (FIFO) de equipes disponíveis, uma por tipo.** “A equipe disponível há mais tempo
tem preferência” é exatamente uma fila: quem fica livre entra no fim, quem é escolhida sai do início;
ambos O(1). Uma lista de cadastro simples guarda todas as equipes (elas são poucas, então busca por
nome em O(n) e “listar em atendimento” são baratos e mantêm a ordem de cadastro). Cada equipe
aponta para o chamado que atende (`NULL` se disponível), o que responde “quem está em qual chamado”.

**Módulo 4 – Lista duplamente encadeada (com ponteiro para o fim).** O histórico só cresce no fim
(O(1)) e é navegado em páginas de 5 nos dois sentidos; o ponteiro dupla permite **voltar** a página
andando 5 nós para trás, sem índices nem cópias. Consultas estratégicas (por equipe, por instalação,
cancelados, por tipo) são varreduras O(n) do histórico — implementamos as quatro, via predicado.

## Regras técnicas atendidas

* **Alocação única:** cada Instalação, Chamado e Equipe é criada uma vez com `calloc`. As estruturas
  guardam só ponteiros; os campos de encadeamento (`prox_hash`, `sem_ant/sem_prox`, `heap_idx`,
  `hist_ant/hist_prox`, `prox_fila`, `prox_cadastro`) ficam dentro da própria entidade.
* **Mesmo nó ao mudar de lugar:** chamado heap → equipe → histórico, e equipe fila → atendimento →
  fila, mudam apenas ponteiros (nunca `free` + `malloc`, nunca cópia). O rehash da tabela religa os
  mesmos nós.
* **Propriedade da memória:** um chamado pertence a exatamente um dono por vez (heap, equipe ou
  histórico). `central_destroy` libera cada dono, sem vazamentos (verificado com AddressSanitizer
  + LeakSanitizer e UBSan).
* `qsort` é usado apenas para **ordenar uma cópia de ponteiros** ao listar os pendentes; não é
  uma estrutura de dados.
* Desempenho medido: 2.000.000 de instalações + 200.000 ligações em ~1,4 s (`make estresse`).
