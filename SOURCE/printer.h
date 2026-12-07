#ifndef PRINTER_H
#define PRINTER_H

#include "heap_ops.h"

/* =========================================================================
 * MyLISP64 - Impresion de expresiones
 * =========================================================================
 * Los flotantes salen por print_float_dec(v, 4) -- CUATRO decimales.
 * Ver el comentario de print_float_dec en numprint.h; no se usa printf.
 *
 * GUARD DE PROFUNDIDAD, mismo motivo que en parser.h: PrintExpr() se
 * llama a si misma sobre el CAR de cada par. Sobre el CDR NO recursa,
 * avanza en un bucle -- asi que una lista de 500 elementos cuesta UN
 * nivel, no 500. Lo que sube la profundidad es el ANIDAMIENTO, y en los
 * programas reales del proyecto el maximo medido es 9 (CAS.lsp y
 * TicTacToe.lsp). El guard esta para lo que el evaluador pueda construir
 * en tiempo de ejecucion, que no tiene por que parecerse a lo que se
 * escribio.
 *
 * Los nombres de simbolo y el contenido de los strings salen del heap en
 * ASCII y se imprimen con fputs_ascii(), que los traduce a pantalla.
 * ========================================================================= */

/* Mismo valor que PROFUNDIDAD_MAXIMA del parser, pero constante propia:
 * son dos recursiones distintas, sobre estructuras distintas, y no hay
 * ningun motivo para que compartan tope si un dia hay que calibrarlas
 * por separado. */
#define PROFUNDIDAD_MAXIMA_PRINT 32

void PrintExpr(CellIdx idx);

/* Diagnostico, para calibrar igual que en el parser. */
extern int PrinterProfundidadMaxima;

#endif
