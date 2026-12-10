# Operação Temporal – Central de Despacho da Rede Elétrica

Projeto em C (gcc, `-Wall -Wextra`, sem erros nem avisos), sem nenhuma biblioteca pronta de
estruturas de dados. Todos os dados são **fictícios**.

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

## Decisões onde o enunciado não define o comportamento

1. **Urgência 1 = fio caído**, mesmo em serviço essencial (a regra 1 vence a 2). Urgência 2 = tipo
   de instalação “serviço essencial”; urgência 3 = demais.
2. **Tipo de equipe exigido:** fio caído → *linha viva*; poste, transformador e falta de energia →
   *rede*. Correspondência estrita (linha viva não cobre chamados de rede).
3. **Falta de equipe não trava ninguém:** como cada tipo de chamado exige um tipo de equipe, a Central
   mantém dois heaps. `despachar` escolhe o mais urgente **entre os chamados cujo tipo de equipe tem
   alguém livre**. Se não houver nenhum, a central avisa e os chamados permanecem na fila. Assim,
   faltar equipe de linha viva não deixa o hospital esperando com equipes de rede ociosas.
   O “próximo chamado” (`chamado_proximo`) continua sendo o globalmente mais urgente.
4. **Chamado duplicado:** se a instalação já tem chamado ativo (aberto ou em atendimento), nenhum
   chamado novo é criado e o cliente é informado. Se o chamado ainda está aberto e a nova ligação traz
   informação mais grave (ex.: “falta” → “fio caído”), a urgência é **elevada**, mantendo o nº de
   chegada original.
5. **Status da instalação:** é sempre controlado pelos chamados (nasce “Com energia”; `inst_upd` altera
   só titular e tipo). Isso mantém a regra “sem energia ⇔ há chamado ativo”.
6. **Remover instalação com chamado ativo é recusado.** Chamados guardam apenas a UC, então o histórico
   continua válido mesmo depois de a instalação ser removida.
7. **Cancelar** só vale para chamado ainda *aberto* (na Central). Um chamado já em atendimento é
   encerrado pela equipe (`encerrar`). O cancelamento é feito pela UC do cliente.
8. **Equipe nova** entra no fim da fila de disponíveis na ordem de cadastro. Nomes de equipe são únicos.
9. **Listagens grandes** (`inst_sem_energia`, `inst_tipo`, `chamado_pend`) mostram 20 itens por padrão
   (aceitam um limite; `0` = todos) para não despejar milhões de linhas.
10. O histórico mantém o cursor da página atual; novos chamados são anexados ao fim sem mexer nele.

## Dúvidas para levar ao professor

(Preencher com as respostas na entrega. Entre parênteses, a suposição que adotamos.)

* O tipo de equipe pode ser flexível (linha viva atender chamado de rede quando não há equipe de rede)?
  (Não: correspondência estrita.)
* Um chamado já despachado pode ser cancelado? (Não: só encerrado.)
* Ao ligar novamente com informação mais grave, a urgência do chamado existente pode subir?
  (Sim.)
* Chamado “falta de energia” em serviço essencial deve mesmo ser urgência 2 e o de fio caído, 1,
  independentemente da instalação? (Sim.)
* Despachar pode “pular” o chamado do topo quando falta equipe do tipo dele? (Sim, para o próximo
  mais urgente que tenha equipe.)
