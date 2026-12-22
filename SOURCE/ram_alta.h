#ifndef RAM_ALTA_H
#define RAM_ALTA_H

/* =========================================================================
 * MyLISP64 - Mapa de la RAM alta ($A000-$BFFF, bajo la ROM de BASIC)
 * =========================================================================
 * v1.5. Desde que la symtab vive en la REU (reu.h), esta zona de 8 KB
 * ya no la ocupa la tabla de simbolos. Se usa por DIRECCION FIJA, sin
 * declararla al enlazador (c64-mylisp64.scm), y SOLO se puede leer
 * mientras la ROM de BASIC esta desconectada ($01 = $36): main() lo pone
 * al empezar y lo quita antes de volver. (Escribir va a la RAM siempre;
 * leer con la ROM conectada devolveria la ROM.) El DMA de la REU ve
 * siempre la RAM, con o sin ROM.
 *
 * POR QUE AQUI Y NO EN `zdata`: cada byte de variable que sale de la
 * ventana `program` ($0801-$9FFF, ya casi llena) son bytes libres para
 * codigo. NO se mueven aqui las variables que usen el arranque del
 * runtime de C ni exit() (corren con la ROM conectada).
 *
 *   direccion   bytes   que
 *   $A000-$B4FF  5376   CODIGO del modulo IO (seccion code_io, ver abajo)
 *   $B500-$B6FF   512   hash de la symtab (reu.h, SYMHASH_RAM_BASE)
 *   $B700-$B8FF   512   Line         (lexer.c)         501 usados
 *   $B900-$BAFF   512   buffer_generico  (entrada_multilinea.c)
 *   $BB00-$BCFF   512   entrada_generica (entrada_multilinea.c)
 *   $BD00-$BDFF   256   bloque del GC por bloques (heap_ops.c)
 *   $BE00-$BEFF   256   strMap (gc.c)                 255 usados
 *   $BF00-$BFFF   256   buffer de transferencia de io.c (DIR/SAVE/RESTORE)
 *
 * CODIGO EN $A000-$B4FF (v1.5): lo que va en la seccion `code_io` (io.c
 * entero y las funciones de SAVE/RESTORE de heap_ops.c y fileio.c, con
 * `#pragma clang section`) lo coloca el enlazador en la memoria `programHi`
 * (c64-mylisp64.scm), pegada a `program`. Solo se llama desde codigo del
 * interprete mientras corre con $01 = $36, o sea con la ROM de BASIC
 * fuera. La biblioteca de C y exit() NO estan ahi: siguen en `program`,
 * porque se ejecutan despues de que main() reconecte la ROM.
 *
 * Solo se activa con -DBUFFERS_ALTOS (Makefile del interprete). Los
 * bancos de pruebas (Makefile.sondas, *_test.c) compilan sin esa
 * definicion y siguen usando arrays normales: no ponen la ROM fuera.
 * ========================================================================= */

#define LINE_RAM_BASE       0xB700
#define BUFGEN_RAM_BASE     0xB900
#define ENTRADAGEN_RAM_BASE 0xBB00
#define BLOQUE_RAM_BASE     0xBD00
#define STRMAP_RAM_BASE     0xBE00
#define IOBUF_RAM_BASE      0xBF00

#endif
