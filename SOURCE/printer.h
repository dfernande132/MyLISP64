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

/* Constante propia, independiente de PROFUNDIDAD_MAXIMA del parser: son
 * dos recursiones distintas, sobre estructuras distintas, y con recursos
 * distintos (el printer gasta cstack, ~82 B por nivel medido en MEGA65,
 * porque su marco lleva los buferes de nombre y de texto; el parser gasta
 * pila de hardware). Ademas cuentan en unidades distintas: aqui cada
 * nivel es UNA lista anidada, mientras que el parser cuenta dos unidades
 * por parentesis: 32 niveles de impresion y un contador de 64 en el
 * parser son del mismo orden, pero sin garantia estricta (p. ej. cada
 * comilla cuesta 1 unidad en el parser y un nivel de lista al imprimir
 * (QUOTE x)). Si se subiera el tope del parser habria que revisar este. */
#define PROFUNDIDAD_MAXIMA_PRINT 32

void PrintExpr(CellIdx idx);

/* Diagnostico, para calibrar igual que en el parser. */
extern int PrinterProfundidadMaxima;

#endif
