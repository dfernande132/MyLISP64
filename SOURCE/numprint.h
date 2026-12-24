#ifndef NUMPRINT_H
#define NUMPRINT_H

/* =========================================================================
 * MyLISP64 - Impresion de numeros sin printf()
 * =========================================================================
 * Se imprime con con_putchar() y aritmetica a mano en vez de printf(): asi no
 * se arrastra el formateador de la biblioteca de C, que ocupa kilobytes de
 * programa que en el C64 no sobran.
 * ========================================================================= */

/* Imprime un unsigned long en decimal, sin ceros a la izquierda. */
void print_udec(unsigned long v);

/* Igual que print_udec pero con signo. */
void print_dec(long v);

/* Imprime un float con un numero FIJO de decimales (sin redondear: trunca).
 * El printer usa 4, que es el formato de MyLISP en todas sus versiones;
 * la salida de CAS.LSP se compara entre maquinas expresion por expresion,
 * asi que el numero de decimales es parte de lo que se verifica. */
void print_float_dec(float v, unsigned char decimales);

#endif
