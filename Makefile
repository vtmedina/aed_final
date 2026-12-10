CC      = gcc
CFLAGS  = -Wall -Wextra -O2 -g
OBJS    = tipos.o instalacoes.o chamados.o equipes.o historico.o central.o main.o
HEADERS = tipos.h instalacoes.h chamados.h equipes.h historico.h central.h

all: central gerador

central: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

gerador: gerador.o
	$(CC) $(CFLAGS) -o $@ gerador.o

%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c $< -o $@

# Cenário pequeno e legível (comandos escritos à mão)
demo: central
	./central < exemplo.txt

# Cenário gerado: 2.000 instalações, 6 equipes, 300 ligações
teste: central gerador
	./gerador 2000 6 300 7 > cenario.txt
	./central < cenario.txt

# Estresse: 2 milhões de instalações, 50 equipes, 200 mil ligações (saída descartada)
estresse: central gerador
	./gerador 2000000 50 200000 1 > cenario_grande.txt
	time ./central -q < cenario_grande.txt > /dev/null

# Verificação de vazamentos (requer valgrind)
memcheck: central gerador
	./gerador 3000 6 400 3 > cenario_mem.txt
	valgrind --leak-check=full --error-exitcode=1 ./central -q < cenario_mem.txt > /dev/null

clean:
	rm -f *.o central gerador cenario*.txt

.PHONY: all demo teste estresse memcheck clean
