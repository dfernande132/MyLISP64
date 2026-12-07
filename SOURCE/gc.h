#ifndef GC_H
#define GC_H

/* =========================================================================
 * MyLISP64 - Recolector de basura mark-sweep
 * =========================================================================
 * El marcado es ITERATIVO, con una pila explicita en la REU. Ver el
 * comentario de MarkCell en gc.c.
 *
 * LiveUsagePercent() vive en heap_ops.h (es aritmetica sobre contadores
 * del heap, y tenerla aqui obligaria a que (STATUS) dependiera de este
 * modulo).
 * ========================================================================= */

#include "heap_ops.h"

/* Profundidad maxima alcanzada por la pila de marcado, para diagnostico.
 * Sirve para saber cuanta pila se usa de
 * verdad frente a la cota teorica. */
extern unsigned int GCProfundidadMaxima;

/* Recorre y marca todo lo alcanzable desde NIL_CELL, T_CELL, y las dos
   raices que se le pasen (normalmente T_CELL ya viene marcado aparte,
   pero se acepta como parametro por si en el futuro hay mas de una
   raiz fija) -- despues barre el heap principal y compacta strtab.
   NUNCA debe llamarse a mitad de una evaluacion (solo entre
   iteraciones del REPL/LOAD) -- de lo
   contrario, celdas temporales en la pila de C que el GC no puede ver
   podrian perderse. */
/* Cuantas veces ha corrido el recolector y cuantas celdas recupero la
 * ultima vez. El GC no imprime nada; estos dos numeros son la unica
 * forma de verlo, y los saca (STATUS). */
extern unsigned int GCVeces;
extern long GCUltimaRecuperadas;

void CollectGarbage(CellIdx raizExtra1, CellIdx raizExtra2);

/* 1 si conviene disparar el GC ahora: LiveUsagePercent >= umbral, O
   nstrs >= umbral% de MAXSTR (la doble condicion evita que programas
   pesados en strings agoten strtab sin que el heap principal lo note).
   Se usa 80 en el REPL y 50 durante LOAD. */
int DeberiaDispararseGC(int umbralPorcentaje);

#endif