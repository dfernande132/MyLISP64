#ifndef COLORS_H
#define COLORS_H

#include "consola.h"

/* =========================================================================
 * MyLISP64 - Color de pantalla
 * =========================================================================
 * El color de texto se cambia mandando un BYTE DE CONTROL PETSCII por la
 * salida estandar, que el driver de pantalla del KERNAL interpreta como
 * "cambia de tinta".
 *
 * Hay CUATRO ROLES de color (entrada / resultado / error / instrucciones)
 * mas los del banner; el resto del codigo llama a INK(COLOR_...) y no
 * conoce los colores concretos.
 *
 * TEMA OSCURO: fondo en gris oscuro (indice 11) y borde en gris claro
 * (indice 15, ver inicio.h); entrada en blanco, resultados en verde
 * claro, informativos en azul claro, errores en rojo claro.
 * ========================================================================= */

/* Codigos de CONTROL PETSCII de tinta. OJO: NO son el indice de paleta
 * 0-15 (eso es lo que va a $D020/$D021, ver inicio.h) -- son bytes de
 * control distintos.
 *
 *   indice:  0    1   2   3    4    5   6   7    8    9   10   11   12   13   14   15
 *   codigo: 144   5  28  159  156  30  31  158  129  149  150  151  152  153  154  155
 */
#define TINTA_NEGRO         144
#define TINTA_BLANCO          5
#define TINTA_ROJO           28
#define TINTA_CIAN          159
#define TINTA_ROSA          156
#define TINTA_VERDE          30
#define TINTA_AZUL           31
#define TINTA_AMARILLO      158
#define TINTA_NARANJA       129
#define TINTA_MARRON        149
#define TINTA_ROJO_CLARO    150
#define TINTA_GRIS_OSCURO   151
#define TINTA_GRIS_MEDIO    152
#define TINTA_VERDE_CLARO   153
#define TINTA_AZUL_CLARO    154
#define TINTA_GRIS_CLARO    155

/* INK(): manda el byte de control de tinta por con_putchar().
 *
 * NO existe PAPER(): el fondo no es un codigo de control, es el registro
 * $D021 del VIC-II, y se pone UNA sola vez al arrancar desde
 * mostrar_inicio() (inicio.c). */
#define INK(c) con_putchar((char)(c))

/* --- los cuatro roles de MyLISP, mas los del banner --- */
#define COLOR_ENTRADA     TINTA_BLANCO
#define COLOR_RESULTADO   TINTA_VERDE_CLARO
/* COLOR_ERROR: rojo claro. Contraste sobre el fondo gris oscuro, medido
 * en MEGA65 con su paleta (la del C64 es distinta y no se ha re-medido):
 *
 *     rojo(2)        1.81
 *     marron(9)      1.24
 *     rosa(4)        2.29
 *     naranja(8)     2.45
 *     rojo claro(10) 2.79   <- elegido
 *     amarillo(7)    6.59   (alternativa, el unico rojizo que pasa de 4.5)
 *
 * En esa medicion solo blanco (7.08), amarillo (6.59), verde claro (5.78),
 * cian (5.65) y verde (5.17) pasan de 4.5: la familia calida se cae
 * porque la luminancia percibida es 71.5% verde. El rojo claro suspende
 * ese umbral, pero se distingue del resto de roles por tono. */
#define COLOR_ERROR       TINTA_ROJO_CLARO  /* mensajes de error */
/* #define COLOR_ERROR    TINTA_AMARILLO */ /* alternativa */
#define COLOR_INSTRUC     TINTA_AZUL_CLARO        /* informativos: instrucciones, "cargando...", "adios" */
#define COLOR_PROMPT      TINTA_BLANCO      /* mismo tono que la entrada */
#define COLOR_TITULO      TINTA_AZUL_CLARO  /* bloques del logo */

/* ---- Banner ----
 *
 * COLOR_TITULO_ACENTO: segunda tinta del logo (la marca '~' de BANNER.INI).
 *
 * COLOR_SUBTITULO: tinta fuerte para las lineas que hay que leer si o
 * si -- que es esto y como se sale.
 *
 * COLOR_VERSION: GRIS CLARO. Es metadato (version) y no debe competir con
 * el subtitulo.
 *
 * COLOR_COPYRIGHT: NO puede ser TINTA_GRIS_OSCURO: es el indice 11, el
 * MISMO que FONDO en inicio.h, y la linea saldria invisible. */
#define COLOR_TITULO_ACENTO TINTA_BLANCO    /* segunda tinta del logo */
#define COLOR_SUBTITULO     TINTA_BLANCO      /* subtitulo e instrucciones */
#define COLOR_VERSION       TINTA_GRIS_CLARO  /* metadato: version */
#define COLOR_COPYRIGHT     TINTA_GRIS_CLARO  /* no GRIS_OSCURO: seria invisible */

/* COLOR_CABECERA: cabeceras de categoria de HELP.INI (la marca '*' de
 * help.c). Rol NUEVO, no un alias de otro: tiene que destacar CONTRA el
 * cuerpo blanco del texto de ayuda, que es el trabajo contrario al de
 * COLOR_VERSION (metadato, que quiere ser mas callado que el cuerpo).
 * Verde claro. Coincide con COLOR_RESULTADO a proposito: las dos cosas
 * las dice el interprete. */
#define COLOR_CABECERA    TINTA_VERDE_CLARO

#endif
