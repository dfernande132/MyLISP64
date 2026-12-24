#include "consola.h"
#include "numprint.h"

void print_udec(unsigned long v) {
    char digits[11]; /* 32 bits sin signo caben en 10 digitos + margen */
    int i = 0;

    if (v == 0) {
        con_putchar('0');
        return;
    }
    while (v > 0 && i < (int)sizeof(digits)) {
        digits[i++] = (char)('0' + (v % 10));
        v /= 10;
    }
    while (i > 0) {
        con_putchar(digits[--i]);
    }
}

void print_dec(long v) {
    if (v < 0) {
        con_putchar('-');
        /* Ojo: -LONG_MIN desborda un long con signo. No nos protegemos
         * de ese caso extremo aqui porque el lexer ya rechaza cualquier
         * entero que se acerque a MAXLONG con LEXERR_INT_OVERFLOW antes
         * de que llegue a guardarse en int_val. */
        print_udec((unsigned long)(-v));
    } else {
        print_udec((unsigned long)v);
    }
}

void print_float_dec(float v, unsigned char decimales) {
    long ip;
    float frac;
    unsigned char i;

    if (v < 0.0f) {
        con_putchar('-');
        v = -v;
    }
    ip = (long)v;
    print_udec((unsigned long)ip);
    con_putchar('.');

    frac = v - (float)ip;
    for (i = 0; i < decimales; i++) {
        int digit;
        frac *= 10.0f;
        digit = (int)frac;
        con_putchar((char)('0' + digit));
        frac -= (float)digit;
    }
}
