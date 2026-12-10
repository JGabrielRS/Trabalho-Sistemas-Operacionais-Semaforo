CC = gcc

CFLAGS = -Wall -Wextra -Wpedantic -g
CPPFLAGS = -Iinclude
LDLIBS = -pthread -lrt

.PHONY: all test clean

run: all
	build/atendimento

all: atendimento analista controlador cliente

atendimento: src/atendimento.c
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) \
		src/atendimento.c src/aux.h src/fila.h src/fila.c \
		-o build/atendimento

analista: src/analista.c src/logger.c include/logger.h
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) \
		src/analista.c src/logger.c \
		-o build/analista $(LDLIBS)

controlador: tests/test_controlador.c src/logger.c include/logger.h analista
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) \
		tests/test_controlador.c src/logger.c \
		-o build/controlador $(LDLIBS)

cliente: src/cliente.c
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) \
		src/cliente.c \
		-o build/cliente

test: controlador
	rm -f lng.txt lng.txt.tmp
	build/controlador

clean:
	rm -rf build/ lng.txt lng.txt.tmp demanda.txt
