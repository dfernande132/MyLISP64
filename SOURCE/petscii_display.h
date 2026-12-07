#ifndef PETSCII_DISPLAY_H
#define PETSCII_DISPLAY_H

#include <stdio.h>

/* =========================================================================
 * MyLISP64 - Traduccion ASCII -> pantalla
 * =========================================================================
 * Texto de tiempo de ejecucion (nombres de simbolo, contenido de strings
 * recuperados del heap) es ASCII real; esta traduccion lo convierte a lo
 * que hay que escribir con putchar() para que el juego de caracteres
 * mayusculas/minusculas del C64 lo dibuje como el caracter correcto.
 *
 * ascii_a_petscii_pantalla() es la operacion INVERSA de
 * petscii_input_to_ascii() (que esta en main.c y es especifica del
 * REPL/teclado).
 *
 * Solo usa constantes NUMERICAS (97, 122, 65, 90, 128, 32), no literales
 * de caracter ('a', 'z'...).
 * ========================================================================= */

char ascii_a_petscii_pantalla(char c);

/* fputs(), pero traduciendo cada byte con ascii_a_petscii_pantalla()
 * antes de mostrarlo. Se usa para TODO texto que sale por pantalla: los
 * literales del codigo fuente son ASCII real y se traducen aqui, una sola
 * vez, en tiempo de ejecucion. */
void fputs_ascii(const char *s, FILE *out);

/* -------------------------------------------------------------------------
 * Elige el juego de caracteres mayusculas/minusculas del C64. Es la otra
 * mitad de lo que hace ascii_a_petscii_pantalla(): sin el, todo lo que se
 * imprima con fputs_ascii() saldria con las mayusculas y minusculas
 * cambiadas. Ver petscii_display.c.
 * ------------------------------------------------------------------- */
void c64_set_lowercase_charset(void);

#endif
