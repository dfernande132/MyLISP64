#include "errores.h"
#include "colors.h"
#include "petscii_display.h"

void mostrar_error(const char *msg) {
    INK(COLOR_ERROR);
    fputs_ascii(msg);
    con_putchar('\n');
    INK(COLOR_ENTRADA);
}

void mostrar_error_dato(const char *msg, const char *dato) {
    INK(COLOR_ERROR);
    fputs_ascii(msg);
    fputs_ascii(dato);
    con_putchar('\n');
    INK(COLOR_ENTRADA);
}
