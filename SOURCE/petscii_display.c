#include <stdint.h>
#include "petscii_display.h"
#include "consola.h"

char ascii_a_petscii_pantalla(char c) {
    unsigned char uc = (unsigned char)c;
    if (uc >= 97 && uc <= 122) {
        return (char)(uc - 32);
    }
    if (uc >= 65 && uc <= 90) {
        return (char)(uc + 128);
    }
    return c;
}

void fputs_ascii(const char *s) {
    while (*s != '\0') {
        con_putchar(ascii_a_petscii_pantalla(*s));
        s++;
    }
}

/* En el C64 el juego mayusculas/minusculas se elige mandando el codigo de
 * control 14 por CHROUT. La tabla de ascii_a_petscii_pantalla() de arriba
 * se corresponde con ese juego (A-Z -> $C1-$DA, a-z -> $41-$5A).
 *
 * El codigo 8 despues desactiva el cambio de juego con SHIFT+C=, para que
 * una pulsacion accidental no deje la pantalla en mayusculas/graficos
 * (comportamiento documentado del KERNAL del C64). */
void c64_set_lowercase_charset(void) {
    con_putchar(14);
    con_putchar(8);
}
