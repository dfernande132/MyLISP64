#include <stdio.h>
#include "petscii_display.h"
#include <stdint.h>
#include "inicio.h"
#include "colors.h"
#include "messages.h"
#include "help.h"
#include "numprint.h"

/* 147 = PETSCII CLR/HOME (borrar pantalla + cursor arriba). */
#define PETSCII_CLR 147

/* =========================================================================
 * EL LOGO Y LA AYUDA VIVEN EN EL DISCO
 * =========================================================================
 * El arte del logo esta en BANNER.INI, en el disco, y lo dibuja
 * volcar_fichero() de help.c con un sistema de marcas por linea (marca
 * '#' para arte de bloques, '~' para el cambio a la tinta de acento).
 *
 * Dos razones, en este orden:
 *   1. El espacio de programa es limitado. El arte y el texto de ayuda
 *      son datos, no codigo: en el disco no ocupan memoria y pueden
 *      crecer.
 *   2. Se puede editar el banner con cualquier editor de texto y sin
 *      recompilar. Por eso el formato usa marcas ASCII y no los bytes
 *      18/146 en crudo -- ver help.c.
 *
 * RESPALDO: si BANNER.INI no esta (disco distinto, fichero borrado), se
 * imprime MSG_BANNER_RESPALDO en texto plano con la tinta del logo. NO se
 * deja la pantalla muda y NO se compila un logo de reserva: eso devolveria
 * al programa justo lo que esta decision saca de el.
 *
 * La geometria del arte esta documentada junto al propio arte, en
 * BANNER.INI.
 * ========================================================================= */

void mostrar_inicio(void) {
    /* Borde/fondo ANTES del CLR/HOME: asi la pantalla se borra ya con el
     * color de fondo definitivo, en vez de borrarse con el anterior y
     * cambiar despues. */
    *(volatile uint8_t *)0xD020UL = BORDE;
    *(volatile uint8_t *)0xD021UL = FONDO;

    putchar((char)PETSCII_CLR);

    putchar('\n');

    if (!volcar_fichero(BANNER_FICHERO, 0)) {
        /* Sin BANNER.INI: nombre en texto plano, con la tinta del logo.
         */
        INK(COLOR_TITULO);
        fputs_ascii(MSG_BANNER_RESPALDO, stdout);
        putchar('\n');
        INK(COLOR_ENTRADA);
    }

    putchar('\n');

    /* Subtitulo: es la linea que dice QUE es esto, asi que va en la
     * tinta de mas contraste de la pantalla (blanco sobre gris oscuro). */
    INK(COLOR_SUBTITULO);
    fputs_ascii(MSG_TITULO, stdout);
    putchar('\n');

    /* Sello: version y procedencia. Es metadato -- se lee una vez y no
     * debe competir con el subtitulo, de ahi el gris claro. */
    INK(COLOR_VERSION);
    fputs_ascii(MSG_VERSION, stdout);
    putchar('\n');
    INK(COLOR_COPYRIGHT);
    fputs_ascii(MSG_COPYRIGHT, stdout);
    putchar('\n');

    /* Lo que se LEE del hardware y conviene tener a la vista: el tamano
     * de la REU encontrada. La mide main() antes de llamar aqui
     * (reu_bancos() escribe en la REU y solo puede ir al arrancar);
     * bancos de 64 KB, de ahi el desplazamiento de 6. */
    INK(COLOR_VERSION);
    fputs_ascii(MSG_REU_PREFIJO, stdout);
    print_udec((unsigned long)ReuBancos << 6);
    fputs_ascii(MSG_REU_KB, stdout);
    fputs_ascii(MSG_CPU_ARRANQUE, stdout);
    print_udec((unsigned long)CpuMhz);
    fputs_ascii(MSG_CPU_MHZ, stdout);
    putchar('\n');
    fputs_ascii(MSG_TURBO_AVISO, stdout);
    putchar('\n');

    putchar('\n');

    /* Instrucciones: es lo unico que un usuario nuevo TIENE que leer,
     * asi que van tambien en la tinta fuerte, no en COLOR_INSTRUC
     * (azul claro, 2.85 sobre este fondo). COLOR_INSTRUC se deja como
     * esta porque main.c lo usa para otras cosas -- ver la nota de
     * colors.h. */
    INK(COLOR_SUBTITULO);
    fputs_ascii(MSG_INSTRUCCIONES, stdout);
    putchar('\n');
    fputs_ascii(MSG_ESCRIBE_BYE, stdout);
    putchar('\n');
    putchar('\n');

    INK(COLOR_ENTRADA);
}
