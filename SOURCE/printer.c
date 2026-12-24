#include "consola.h"
#include "printer.h"
#include "numprint.h"
#include "petscii_display.h"


int PrinterProfundidadMaxima = 0;

static int profundidad = 0;

void PrintExpr(CellIdx idx) {
    /* locales automaticos (NO static): PrintExpr es recursiva (el caso
     * TPAIR se llama a si misma), asi que cada invocacion necesita su
     * propia copia -- si fueran static, dos llamadas anidadas (una
     * lista dentro de otra) compartirian la misma variable y se
     * corromperian entre si. Es logica de C, no de CPU. */
    CellIdx inner, numcell, dencell;
    char nombre[SYMLEN + 1];
    char texto[MAXSTRLEN + 1];

    if (profundidad >= PROFUNDIDAD_MAXIMA_PRINT) {
        /* Sin letras: el flag PETSCII no toca estos caracteres. */
        fputs_ascii("...");
        return;
    }
    profundidad++;
    if (profundidad > PrinterProfundidadMaxima) {
        PrinterProfundidadMaxima = profundidad;
    }

    switch (GetTag(idx)) {
        case TNIL:
            fputs_ascii("NIL");
            break;

        case TSYM:
            SymtabGet(GetSymIdx(idx), nombre);
            fputs_ascii(nombre);
            break;

        case TSTRING:
            StrtabGet(GetStrIdx(idx), texto);
            con_putchar('"');
            fputs_ascii(texto);
            con_putchar('"');
            break;

        case TINT:
            print_dec(GetIntValue(idx));
            break;

        case TRAT:
            inner   = GetCar(idx);
            numcell = GetCar(inner);
            dencell = GetCdr(inner);
            print_dec(GetIntValue(numcell));
            con_putchar('/');
            print_dec(GetIntValue(dencell));
            break;

        case TFLOAT:
            /* cuatro decimales, como el printf("%.4f") del original */
            print_float_dec(GetFloatValue(idx), 4);
            break;

        case TPAIR:
            con_putchar('(');
            PrintExpr(GetCar(idx));
            idx = GetCdr(idx);
            /* Sobre el CDR se avanza en BUCLE, no recursando: una lista
             * de 500 elementos cuesta un solo nivel de profundidad. */
            while (GetTag(idx) == TPAIR) {
                con_putchar(' ');
                PrintExpr(GetCar(idx));
                idx = GetCdr(idx);
            }
            if (GetTag(idx) != TNIL) {
                con_putchar(' ');
                con_putchar('.');
                con_putchar(' ');
                PrintExpr(idx);
            }
            con_putchar(')');
            break;

        default:
            con_putchar('?');
            break;
    }

    profundidad--;
}
