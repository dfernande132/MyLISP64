#ifndef LOAD_H
#define LOAD_H

/* =========================================================================
 * MyLISP64 - (LOAD "fichero")
 * =========================================================================
 * Un bucle de LeerExpresionCompleta() sobre un lector de FICHERO en vez de
 * un lector de TECLADO. La capa de E/S de debajo es fileio.c sobre el
 * KERNAL (ver fileio.h); fichero_leer_linea() entrega una linea cada vez,
 * sin buffer intermedio.
 *
 * El punto de llamada esta en eval_iterativo.c y acepta las dos formas:
 * (LOAD "fichero") con cadena y (LOAD fichero) con simbolo, el argumento
 * sin evaluar en ambos casos.
 * ========================================================================= */

void DoLoad(const char *nombre);

#endif
