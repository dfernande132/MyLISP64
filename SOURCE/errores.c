#include <stdio.h>
#include "errores.h"
#include "colors.h"
#include "petscii_display.h"

void mostrar_error(const char *msg) {
    INK(COLOR_ERROR);
    fputs_ascii(msg, stdout);
    putchar('\n');
    INK(COLOR_ENTRADA);
}

void mostrar_error_dato(const char *msg, const char *dato) {
    INK(COLOR_ERROR);
    fputs_ascii(msg, stdout);
    fputs_ascii(dato, stdout);
    putchar('\n');
    INK(COLOR_ENTRADA);
}
