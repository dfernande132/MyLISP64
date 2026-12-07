#ifndef INICIO_H
#define INICIO_H

/* =========================================================================
 * MyLISP64 - Pantalla de inicio
 * =========================================================================
 * Capa de presentacion pura, separada del REPL. El C64 ya arranca en modo
 * texto de 40 columnas; lo unico que hace falta es poner borde/fondo y
 * dibujar el arranque (las minusculas las activa main.c).
 *
 * TEMA OSCURO: fondo en gris oscuro (indice 11), borde en gris claro
 * (indice 15), texto en verde claro/azul claro. Los codigos de tinta
 * viven en colors.h; aqui solo los dos INDICES DE PALETA que van directos
 * a los registros del VIC-II ($D020/$D021).
 *
 * La geometria del banner esta en BANNER.INI (ver inicio.c).
 * ========================================================================= */

/* Indices de paleta VIC-II (0-15) para $D020 (borde) / $D021 (fondo).
 * Estos SI son el indice crudo, van al registro de hardware sin ninguna
 * traduccion PETSCII -- no confundir con los codigos de tinta de
 * colors.h. */
#define BORDE  15   /* gris claro (15): marco claro alrededor del fondo oscuro.
 */
#define FONDO  11   /* gris oscuro (11): sin cambios */

/* Pone borde/fondo, borra la pantalla y dibuja el arranque de MyLISP64.
 * Llamar UNA sola vez al arrancar, antes de leer nada del usuario. */
/* Bancos de 64 KB de la REU detectada. Lo rellena main() antes
 * de llamar a mostrar_inicio(), que lo imprime. */
extern unsigned int ReuBancos;
extern unsigned int CpuMhz;   /* MHz medidos al arrancar (turbo.h) */

void mostrar_inicio(void);

#endif
