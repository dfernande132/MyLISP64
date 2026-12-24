#include "consola.h"

/* CHROUT del KERNAL: escribe un byte en el canal de salida actual. Aqui es
 * siempre la pantalla: quien redirige la salida (fileio.c) la devuelve con
 * CLRCHN antes de retornar. */
#define KERNAL_CHROUT ( (void (*)(char)) 0xffd2 )

void con_putchar(char c) {
    if (c == '\n') {
        c = '\r';
    }
    KERNAL_CHROUT(c);
}
