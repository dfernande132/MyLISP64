#include <stdio.h>
#include "load.h"
#include "fileio.h"

#ifdef PERFIL
unsigned long perfil_leer = 0, perfil_parse = 0, perfil_eval = 0,
              perfil_print = 0, perfil_gcchk = 0, perfil_lex = 0;
#endif
#include "lexer.h"
#include "parser.h"
#include "printer.h"
#include "petscii_display.h"
#include "heap_ops.h"
#include "eval.h"
#include "entrada_multilinea.h"
#include "messages.h"
#include "colors.h"
#include "errores.h"
#include "gc.h"

/* Mayusculas: politica de ESTE fichero, no de fileio.c.
 *
 * El directorio de un disco guarda los nombres en PETSCII mayuscula, cuyos
 * bytes coinciden con los de ASCII mayuscula ($41-$5A) -- por eso
 * fileio.c manda el nombre sin traducir (fileio.h). Pero el lexer NO
 * toca el contenido de una cadena: (LOAD "cas.lsp") llega en minusculas
 * tal como se tecleo, y no encontraria nada.
 *
 * Decision de diseno: pasar SIEMPRE a mayusculas, sin
 * reintentos. Se pierde poder abrir un nombre con minusculas de verdad,
 * que en un directorio de disco no es representable de todos modos; y se gana
 * que (LOAD "cas.lsp") y (LOAD "CAS.LSP") sean la misma cosa. */
static void a_mayusculas(const char *origen, char *destino, int max) {
    int i = 0;
    while (origen[i] != '\0' && i < max - 1) {
        char c = origen[i];
        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 32);
        }
        destino[i] = c;
        i++;
    }
    destino[i] = '\0';
}

/* Guard de LOAD anidado. CAS.LSP no hace ninguno (comprobado con grep
 * antes de escribir esto), pero un fichero que lo hiciera corromperia
 * dos cosas a la vez, en silencio:
 *
 *   1. Los buffers de entrada_multilinea.c son UNO solo para todo el
 *      proyecto. Su comentario justifica que sea seguro porque LOAD y el
 *      REPL nunca acumulan a la vez -- cierto para UN nivel, falso para
 *      dos.
 *   2. fileio.c mantiene UN fichero abierto a la vez (fileio.h). El LOAD
 *      interior cerraria el fichero del exterior al abrir el suyo.
 *
 * Mejor un error visible que una corrupcion silenciosa. */
static int cargando = 0;

/* El modulo compartido avisa cuando una linea (o el acumulado) pasa de
 * MAXLEN y se descarta. Aqui solo hay que informar; la
 * comprobacion ya la hace el modulo. */
static void reportar_error_largo(void) {
    mostrar_error(MSG_EXPRESION_LARGA);
}

void DoLoad(const char *nombre) {
    char nombre_disco[MAXSTRLEN + 1];
    CellIdx raiz, valor;
    int errorEvalPrevio, errorFlagPrevio;

    if (cargando) {
        mostrar_error(MSG_LOAD_ANIDADO);
        return;
    }

    a_mayusculas(nombre, nombre_disco, MAXSTRLEN + 1);

    if (!fichero_abrir(nombre_disco, FICHERO_DISPOSITIVO_DISCO)) {
        mostrar_error_dato(MSG_FICHERO_NO_ENCONTRADO, nombre_disco);
        return;
    }

    cargando = 1;
    /* F6: los errores de las expresiones del fichero ya se mostraron
       dentro de LOAD; no deben abortar la expresion que llamo a LOAD
       (EvalError/ErrorFlag se restauran al salir, salvo con HeapError). */
    errorEvalPrevio = EvalError;
    errorFlagPrevio = ErrorFlag;

    INK(COLOR_INSTRUC);
    fputs_ascii(MSG_CARGANDO, stdout);
    fputs_ascii(nombre_disco, stdout);
    putchar('\n');
    INK(COLOR_ENTRADA);

    /* El bucle es el del REPL (main.c): llama a parser_init() y comprueba
     * el texto sobrante, que hacen mas falta aqui que en el REPL -- ver
     * los comentarios de cada una mas abajo.
     *
     * NULL en es_salida: "BYE" dentro de un fichero es texto, no una
     * orden de salir. NULL en anunciar: LOAD no pinta prompt
     * (entrada_multilinea.h). */
#ifdef PERFIL
#define PT0 (t0 = perfil_jiffies())
#define PT1(acum) acum += perfil_jiffies() - t0
    {
    extern unsigned long perfil_jiffies(void);
    unsigned long t0;
#else
#define PT0 0
#define PT1(acum)
#endif
    while ((PT0, LeerExpresionCompleta(fichero_leer_linea, NULL, NULL,
                                 reportar_error_largo)) == 1) {
        PT1(perfil_leer);   /* incluye disco + acumular lineas */

        /* parser_init() por expresion, no una vez al empezar: pone a
         * cero el contador de profundidad ademas de internar QUOTE. Una
         * expresion abortada a medias por un error lexico lo deja
         * descuadrado (parser.h), y un fichero encadena cientos de
         * expresiones seguidas -- si la 3 falla, el contador arrastrado
         * haria saltar el limite de profundidad en la 200 sin motivo.
         * En el REPL esto es higiene; aqui es necesario. */
        (void)PT0;
        parser_init();
        ErrorFlag = 0;
        NextToken();
        PT1(perfil_lex);
        if (LastType == TOK_EOF) {
            continue;   /* linea vacia o solo comentario */
        }

        (void)PT0;
        raiz = ParseExpr();
        PT1(perfil_parse);

        if (HeapError) break;   /* sin memoria: aviso unico en el prompt (main.c) */

        if (ErrorFlag) {
            /* El mensaje concreto ya lo mostro el lexer o el parser. Un
             * error NO aborta la carga: el resto del fichero se sigue
             * leyendo, igual que un error no termina la sesion del
             * REPL. */
            INK(COLOR_ENTRADA);
            continue;
        }

        if (LastType != TOK_EOF) {
            /* Sobraba texto detras de la expresion. Ignorarlo en
             * silencio seria peor en un fichero que en el teclado: se
             * perderia codigo sin que nadie se entere. CAS.LSP no tiene
             * NI UNA linea con dos expresiones de nivel 0, asi que esta
             * comprobacion no rechaza nada valido de ese fichero. */
            mostrar_error_dato(MSG_ERROR_LEXICO, LastText);
            continue;
        }

        EvalError = 0;
        (void)PT0;
        valor = Eval(raiz, GlobalEnv);
        PT1(perfil_eval);

        if (HeapError) break;

        if (!EvalError) {
            /* Se imprime el resultado de cada expresion: en una
             * maquina lenta es la unica senal de progreso, y hace visible
             * donde se atasca una carga. EsVoid filtra DISPLAY/NEWLINE y el grupo STATUS/CLEAN/NEW,
             * que ya han impreso ellos. */
            if (!EsVoid(valor)) {
                (void)PT0;
                INK(COLOR_RESULTADO);
                PrintExpr(valor);
                putchar('\n');
                PT1(perfil_print);
                INK(COLOR_ENTRADA);
            }
        }
        INK(COLOR_ENTRADA);

        /* Umbral 80, el MISMO que el REPL: con la pila de tareas en la
         * REU la profundidad de C es plana, asi que recolectar dentro de
         * LOAD no cuesta mas que en el REPL. */
        (void)PT0;
        if (DeberiaDispararseGC(80)) {
            CollectGarbage(T_CELL, GlobalEnv);
        }
        PT1(perfil_gcchk);
    }
#ifdef PERFIL
    }
#endif

    fichero_cerrar();
    cargando = 0;
    if (!HeapError) {
        EvalError = errorEvalPrevio;
        ErrorFlag = errorFlagPrevio;
    }

    INK(COLOR_INSTRUC);
    fputs_ascii(MSG_CARGA_COMPLETADA, stdout);
    putchar('\n');
    INK(COLOR_ENTRADA);
}
