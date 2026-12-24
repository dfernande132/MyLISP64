# =========================================================================
# MyLISP64 - Makefile (Commodore 64 con REU; Calypsi 5.18)
# =========================================================================
#
#     make                     enlaza mylisp64.prg (mensajes en ingles)
#     make IDIOMA=es           mensajes en espanol
#     make PERFIL=1            con diagnostico en (STATUS): jiffies de disco,
#                              GC y REU, y transferencias. Borra los .o antes
#                              de cambiar de variante: el Makefile no sabe con
#                              que opciones se compilo cada uno.
#
# El .lst del enlazador (ln6502.lst) da el tamano por objeto y el porcentaje
# ocupado de "program": mirarlo en cada enlace.
# =========================================================================

CC = cc6502
AS = as6502
LN = ln6502
TARGET = c64
LINKSCRIPT ?= c64-mylisp64.scm

IDIOMA ?= en
MESSAGES_SRC = messages_$(IDIOMA).c
MESSAGES_OBJ = messages_$(IDIOMA).o

CFLAGS = --target=$(TARGET) -g -O2 -DBUFFERS_ALTOS

ifdef PERFIL
CFLAGS += -DPERFIL
endif

REU_OBJS = reu.o reu_celda.o

REPL_OBJS = inicio.o input.o commands.o help.o $(MESSAGES_OBJ) numprint.o petscii_display.o errores.o consola.o \
            heap_ops.o lexer.o parser.o printer.o pila_tareas.o eval.o racional.o eval_iterativo.o gc.o \
            entrada_multilinea.o fileio.o io.o load.o turbo.o main.o $(REU_OBJS)

all: mylisp64.prg

mylisp64.prg: $(REPL_OBJS) $(LINKSCRIPT)
	$(LN) --target=$(TARGET) --output-format=raw --raw-multiple-memories -l --cross-reference --rtattr exit=simplified -o mylisp64.raw $(LINKSCRIPT) $(REPL_OBJS)
	python unir_prg.py mylisp64 mylisp64.prg
	-python libres.py ln6502.lst

reu.o: reu.c reu.h heap_ops.h
	$(CC) $(CFLAGS) reu.c

reu_celda.o: reu_celda.s
	$(AS) --target=$(TARGET) reu_celda.s

inicio.o: inicio.c inicio.h colors.h messages.h petscii_display.h help.h numprint.h consola.h
	$(CC) $(CFLAGS) inicio.c

$(MESSAGES_OBJ): $(MESSAGES_SRC) messages.h
	$(CC) $(CFLAGS) $(MESSAGES_SRC)

main.o: main.c turbo.h inicio.h colors.h commands.h messages.h input.h numprint.h petscii_display.h errores.h lexer.h parser.h printer.h heap_ops.h eval.h entrada_multilinea.h help.h fileio.h reu.h io.h consola.h
	$(CC) $(CFLAGS) main.c

entrada_multilinea.o: entrada_multilinea.c entrada_multilinea.h lexer.h parser.h
	$(CC) $(CFLAGS) entrada_multilinea.c

turbo.o: turbo.c turbo.h
	$(CC) $(CFLAGS) turbo.c

commands.o: commands.c commands.h
	$(CC) $(CFLAGS) commands.c

input.o: input.c input.h consola.h
	$(CC) $(CFLAGS) input.c

numprint.o: numprint.c numprint.h consola.h
	$(CC) $(CFLAGS) numprint.c

petscii_display.o: petscii_display.c petscii_display.h consola.h
	$(CC) $(CFLAGS) petscii_display.c

errores.o: errores.c errores.h colors.h petscii_display.h consola.h
	$(CC) $(CFLAGS) errores.c

consola.o: consola.c consola.h
	$(CC) $(CFLAGS) consola.c

racional.o: racional.c racional.h heap_ops.h
	$(CC) $(CFLAGS) racional.c

heap_ops.o: heap_ops.c heap_ops.h reu.h
	$(CC) $(CFLAGS) heap_ops.c

lexer.o: lexer.c lexer.h messages.h
	$(CC) $(CFLAGS) lexer.c

parser.o: parser.c parser.h lexer.h racional.h heap_ops.h messages.h errores.h
	$(CC) $(CFLAGS) parser.c

printer.o: printer.c printer.h heap_ops.h numprint.h petscii_display.h consola.h
	$(CC) $(CFLAGS) printer.c

pila_tareas.o: pila_tareas.c pila_tareas.h heap_ops.h reu.h
	$(CC) $(CFLAGS) pila_tareas.c

eval.o: eval.c turbo.h eval.h gc.h heap_ops.h reu.h parser.h printer.h messages.h colors.h errores.h pila_tareas.h eval_iterativo.h numprint.h petscii_display.h input.h lexer.h entrada_multilinea.h io.h consola.h
	$(CC) $(CFLAGS) eval.c

eval_iterativo.o: eval_iterativo.c eval_iterativo.h eval.h load.h heap_ops.h pila_tareas.h messages.h errores.h
	$(CC) $(CFLAGS) eval_iterativo.c

gc.o: gc.c gc.h heap_ops.h reu.h pila_tareas.h
	$(CC) $(CFLAGS) gc.c

fileio.o: fileio.c fileio.h
	$(CC) $(CFLAGS) fileio.c

help.o: help.c help.h fileio.h colors.h petscii_display.h messages.h consola.h
	$(CC) $(CFLAGS) help.c

io.o: io.c io.h fileio.h heap_ops.h reu.h eval.h gc.h parser.h colors.h messages.h errores.h petscii_display.h ram_alta.h consola.h
	$(CC) $(CFLAGS) io.c

load.o: load.c load.h fileio.h lexer.h parser.h printer.h numprint.h petscii_display.h heap_ops.h eval.h entrada_multilinea.h messages.h colors.h errores.h gc.h consola.h
	$(CC) $(CFLAGS) load.c

.PHONY: all clean

clean:
	rm -f *.o mylisp64.prg mylisp64.raw programHi.raw ln6502.lst
