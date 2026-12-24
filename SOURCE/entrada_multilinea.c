#include <string.h>
#include "lexer.h"
#include "parser.h"
#include "entrada_multilinea.h"

/* Unicos buffers de este tipo en todo el proyecto -- antes repl.c
   (Buffer+entrada) y load.c (loadbuf+linea_leida) tenian cada uno su
   propia pareja de MAXLEN+1 bytes. Nunca estan en uso a la vez: LOAD
   siempre termina su propio bucle de acumulacion antes de devolver el
   control al bucle del REPL (aunque (LOAD "x") se invoque desde dentro
   de una expresion del REPL, para entonces el acumulador del REPL ya
   ha terminado su trabajo y esta vacio). */
#ifdef BUFFERS_ALTOS
#include "ram_alta.h"
#define buffer_generico  ((char *) BUFGEN_RAM_BASE)      /* ver ram_alta.h */
#define entrada_generica ((char *) ENTRADAGEN_RAM_BASE)
#else
static char buffer_generico[MAXLEN + 1] = "";
static char entrada_generica[MAXLEN + 1];
#endif

static unsigned char en_cadena;

/* Corta la linea en el ';' de comentario antes de unirla a las anteriores: si
 * no, el lexer descartaba tambien las lineas siguientes de la expresion.
 * en_cadena pasa de linea en linea para no cortar dentro de una cadena. */
static void cortar_comentario(char *s) {
    for (; *s; s++) {
        if (*s == '"') en_cadena ^= 1;
        else if (*s == ';' && !en_cadena) { *s = '\0'; return; }
    }
}

int LeerExpresionCompleta(LectorLinea leer, ComandoDeLinea comando,
                           AnuncioLectura anunciar,
                           ReportarErrorLongitud reportar_error) {
    static int abierto;

    buffer_generico[0] = '\0';
    abierto = 0;

    for (;;) {
        if (anunciar) anunciar(buffer_generico[0] != '\0');

        if (!leer(entrada_generica, MAXLEN)) {
            return 0;   /* EOF real */
        }

        if (buffer_generico[0] == '\0' && comando) {
            int cual = comando(entrada_generica);
            if (cual == 1) {
                return -1;          /* BYE */
            }
            if (cual == 2) {
                continue;           /* ya atendido (HELP): otra linea */
            }
        }

        if (buffer_generico[0] == '\0') en_cadena = 0;
        cortar_comentario(entrada_generica);

        if (buffer_generico[0] == '\0') {
            if ((int)strlen(entrada_generica) > MAXLEN) {
                if (reportar_error) reportar_error();
                continue;
            }
            strcpy(buffer_generico, entrada_generica);
        } else {
            if ((int)strlen(buffer_generico) + 1 + (int)strlen(entrada_generica) > MAXLEN) {
                if (reportar_error) reportar_error();
                buffer_generico[0] = '\0';
                abierto = 0;
                continue;
            }
            strcat(buffer_generico, " ");
            strcat(buffer_generico, entrada_generica);
        }

        abierto += ContarParentesis(entrada_generica);

        if (abierto <= 0) {
            abierto = 0;
            if (buffer_generico[0] != '\0') {
                SetLine(buffer_generico);
                buffer_generico[0] = '\0';
                return 1;
            }
            buffer_generico[0] = '\0';
        }
    }
}