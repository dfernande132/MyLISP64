#ifndef REU_H
#define REU_H

#include "heap_ops.h"

/* =========================================================================
 * MyLISP64 - Mapa de la REU y capa de acceso
 * =========================================================================
 * UN solo sitio calcula donde empieza cada zona, encadenando tamanos. El
 * C64 es una maquina de 64 KB direccionables y no hay forma de apuntar
 * a la REU con un puntero: cada acceso es una transferencia DMA
 * programando los registros de la REU. La celda se trae entera a un
 * bufer de RAM (reu_celda) y se trabaja sobre el bufer.
 *
 * DECISIONES DE DISENO QUE FIJAN ESTE FICHERO:
 *   - REU minima de 512 KB (8 bancos de 64 KB).
 *   - El recorte para caber sale de la pila de tareas (4096 entradas);
 *     MAXCELL es 32768.
 *   - symtab (v1.5): los NOMBRES viven en la REU (16 B por simbolo); en RAM,
 *     en $B500-$B6FF, solo queda un byte de hash por simbolo (heap_ops.c).
 *   - Cache de UNA celda (heap_ops.c); rutina de celda en reu_celda.s.
 *
 * MAPA (512 KB = 524 288 B):
 *
 *   zona      ranura  entradas   bytes     empieza en
 *   heap         8     32768    262 144    0x00000   (bancos 0-3 enteros)
 *   strtab      64       255     16 320    0x40000
 *   pila         8      4096     32 768    0x43FC0
 *   gcstack      2     32768     65 536    0x4BFC0
 *   eqstack      4     32768    131 072    0x5BFC0
 *   symtab      16       512      8 192    0x7BFC0   (v1.5)
 *   -------------------------------------------------
 *   fin                         516 032    0x7DFC0   (sobran 8 256 B)
 *
 * El heap empieza en 0 y ocupa bancos enteros A PROPOSITO: la direccion
 * de la celda i es i*8 sin sumar ninguna base, que es lo que hace corta
 * la rutina de reu_celda.s.
 *
 * El mapa de remapeo de CompactarStrtab (255 bytes) es un array estatico
 * de gc.c, no esta en la REU.
 *
 * TODAS LAS RANURAS SON POTENCIA DE DOS y las direcciones se calculan con
 * DESPLAZAMIENTOS, nunca multiplicando: cc6502 genero mal ciertas
 * multiplicaciones de 32 bits en MEGA65 (no se ha comprobado si afecta al
 * target c64).
 * ========================================================================= */

#define REU_DESPL_CELDA   3      /* 8 bytes, comprobado al arrancar */
#define REU_DESPL_TAREA   3      /* 8 */
#define REU_DESPL_GC      1      /* 2 */
#define REU_DESPL_EQ      2      /* 4 */
#define REU_DESPL_STR     6      /* MAXSTRLEN+1 = 64 en los dos */
#define REU_DESPL_SYM     4      /* SYMLEN+1 = 16 */

#define REU_TAM_CELDA     (1U << REU_DESPL_CELDA)

#define MAX_TAREAS_REU    4096

#define REU_HEAP      0UL
#define REU_STRTAB    (REU_HEAP    + ((unsigned long)MAXCELL        << REU_DESPL_CELDA))
#define REU_PILA      (REU_STRTAB  + ((unsigned long)MAXSTR         << REU_DESPL_STR))
#define REU_GCSTACK   (REU_PILA    + ((unsigned long)MAX_TAREAS_REU << REU_DESPL_TAREA))
#define REU_EQSTACK   (REU_GCSTACK + ((unsigned long)MAXCELL        << REU_DESPL_GC))
#define REU_SYMTAB    (REU_EQSTACK + ((unsigned long)MAXCELL        << REU_DESPL_EQ))

/* Bancos de 64 KB que hacen falta (8 para 512 KB). */
#define REU_BANCOS_NECESARIOS 8

/* Hash de la symtab, en RAM bajo la ROM BASIC: 1 byte por simbolo, 512 B,
 * $B500-$B6FF. Exige $01 = $36 mientras el interprete corre: lo pone y lo
 * quita main(). El mapa de $A000-$BFFF esta en ram_alta.h. */
#define SYMHASH_RAM_BASE  0xB500

/* --- bufer de celda: destino/origen fijo de las transferencias de celda */
extern unsigned char reu_celda[REU_TAM_CELDA];

/* Devuelve 1 si hay una REU. */
unsigned char reu_presente(void);

/* Cuantos bancos de 64 KB tiene (1..256). ESCRIBE un byte en cada banco:
 * llamar solo al arrancar, antes de heap_ops_init(). */
unsigned int reu_bancos(void);

/* Programa los registros fijos (direccion C64 = reu_celda, longitud =
 * una celda). Hay que llamarla una vez antes de la primera transferencia. */
void reu_init(void);

/* Celda idx  <->  reu_celda. Rutas calientes, en reu_celda.s. */
void reu_celda_fetch(unsigned int idx);
void reu_celda_stash(unsigned int idx);

/* Transferencia generica de n bytes entre la RAM y la direccion 'dir' de
 * la REU. Al volver dejan los registros fijos como los dejo reu_init(),
 * que es de lo que dependen las dos rutinas de celda. */
void reu_fetch(void *c64, unsigned long dir, unsigned int n);
void reu_stash(const void *c64, unsigned long dir, unsigned int n);

#endif
