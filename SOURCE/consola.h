#ifndef CONSOLA_H
#define CONSOLA_H

/* =========================================================================
 * MyLISP64 - Salida por pantalla sin stdio
 * =========================================================================
 * Sustituye a putchar()/putc()/fputs() de <stdio.h>. Mientras exista una
 * referencia a stdout, el enlazador arrastra la cadena de FILE/streams y la
 * capa de ficheros de la biblioteca, que este interprete no usa (los
 * ficheros van directos al KERNAL, ver fileio.c). Misma solucion que en
 * MyLISP65.
 * ========================================================================= */

/* Escribe un byte con CHROUT, traduciendo '\n' a '\r' como hacia la
 * biblioteca: el KERNAL baja de linea con retorno de carro. */
void con_putchar(char c);

#endif
