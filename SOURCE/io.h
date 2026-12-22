#ifndef IO_H
#define IO_H

#include "heap_ops.h"

/* =========================================================================
 * MyLISP64 v1.5 - DIR, SAVE y RESTORE (un solo modulo, una sola puerta)
 * =========================================================================
 * DIR      (DIR)           lista los .LSP y .MLS del disco y los bloques libres
 * SAVE     (SAVE "f")      guarda una imagen del estado (heap + simbolos + textos)
 * RESTORE  (RESTORE "f")   la recupera; solo tecleado en el prompt
 *
 * Formato de imagen (todo little-endian), 30 + 8*celdas + 16*simbolos +
 * 64*textos bytes:
 *   0  "MYLS"   4 formato (1)   6 version 1,5
 *   8 MAXCELL  10 MAXSYM  12 SYMLEN  14 MAXSTR  16 MAXSTRLEN  (16 bits cada uno)
 *  18 celdas entregadas  20 simbolos  22 textos  24 GlobalEnv  26 T_CELL
 *  28 celdas (8 B, marca a 0) | simbolos (16 B) | textos (64 B)
 *  final: suma de comprobacion de 16 bits (rotar 1 a la izquierda y sumar el
 *         byte), sobre todo lo anterior
 * ========================================================================= */

extern unsigned int SYM_DIR, SYM_SAVE, SYM_RESTORE;   /* internados en eval_init */
extern unsigned int SYM_VOID;

/* Puerta de los builtins DIR/SAVE/RESTORE (args ya evaluados). */
CellIdx IoBuiltin(unsigned int sym, CellIdx args);

/* Llamada por el REPL ANTES de evaluar una expresion de nivel superior.
 * Si es literalmente (SAVE "f") o (RESTORE "f") la ejecuta aqui y devuelve
 * 1 con el resultado en *valor: asi SAVE puede recolectar basura antes de
 * guardar (solo es seguro entre expresiones del REPL) y RESTORE puede
 * sustituir el estado entero. Devuelve 0 si no es ese caso. */
int IoNivelSuperior(CellIdx raiz, CellIdx *valor);

#endif
