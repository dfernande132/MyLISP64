#include <string.h>
#include "commands.h"

/* Palabras de comando en ASCII real: se comparan contra la entrada. */
const char *CMD_BYE = "BYE";

/* HELP, sin parentesis. No es
 * una forma LISP: no se evalua, no devuelve valor y no puede aparecer
 * dentro de una expresion. Por eso vive aqui y no en la tabla de
 * despacho de eval.c -- meterlo alli costaria una entrada de tabla y
 * haria valido (CAR (HELP)), que no significa nada. */
const char *CMD_HELP = "HELP";

/* TURBO, sin parentesis como HELP: acelera la CPU en un C64 Ultimate. */
const char *CMD_TURBO = "TURBO";

/* Buffer de trabajo a nivel de fichero. La linea completa puede ser de
 * hasta MAXLEN (500) caracteres, pero aqui solo interesan las primeras
 * posiciones: cualquier entrada mas larga que el comando mas largo NO es
 * un comando, y se puede descartar sin copiarla entera. */
#define TAM_COMANDO 16

/* Comparacion comun a todas las palabras de comando: evita duplicar el
 * bucle de mayusculas y, con el, la comprobacion de longitud, que es la
 * parte facil de olvidar. */
static int es_comando(const char *linea, const char *palabra) {
    char buf[TAM_COMANDO];
    int i = 0;

    while (linea[i] != '\0' && i < TAM_COMANDO - 1) {
        char c = linea[i];
        if (c >= 'a' && c <= 'z') {
            c = (char)(c - 32);
        }
        buf[i] = c;
        i++;
    }
    buf[i] = '\0';

    /* Si la linea era mas larga que el buffer, no puede ser un comando:
     * buf lleva solo un prefijo truncado y strcmp lo rechazaria de todos
     * modos, pero se comprueba explicitamente para que la intencion
     * quede clara y no dependa de esa coincidencia. */
    if (linea[i] != '\0') {
        return 0;
    }

    return strcmp(buf, palabra) == 0;
}

int es_comando_bye(const char *linea) {
    return es_comando(linea, CMD_BYE);
}

int es_comando_help(const char *linea) {
    return es_comando(linea, CMD_HELP);
}
int es_comando_turbo(const char *linea) {
    return es_comando(linea, CMD_TURBO);
}
