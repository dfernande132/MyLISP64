#ifndef HELP_H
#define HELP_H

/* =========================================================================
 * MyLISP64 - Volcado de ficheros de texto a pantalla
 * =========================================================================
 * Sistema de marcas por linea para titulos, cabeceras y arte de bloques
 * (ver help.c).
 *
 * POR QUE EL TEXTO VIVE EN EL DISCO Y NO EN EL BINARIO: el espacio de
 * programa es limitado y el texto de ayuda son varios KB de rodata.
 * Sacarlo al disco cuesta el codigo de este fichero una sola vez y deja
 * que el texto crezca sin ocupar memoria. El arte del banner se saca por
 * la misma razon, y de paso se puede editar sin recompilar.
 * ========================================================================= */

/* Vuelca un fichero de texto del disco a la pantalla, interpretando las
 * marcas de columna 0 (ver help.c). 'paginar' a 1 pausa cada
 * LINEAS_POR_PANTALLA lineas esperando una tecla; a 0 lo suelta de un
 * tiron (es lo que quiere el banner de arranque).
 *
 * Devuelve 1 si el fichero se abrio y se volco, 0 si no se pudo abrir.
 * NO imprime nada en caso de fallo: quien llama decide si avisa o si
 * dibuja un respaldo. */
int volcar_fichero(const char *nombre, int paginar);

/* Muestra HELP.INI paginado. Si no esta el fichero, lo dice; no se
 * inventa una ayuda reducida compilada. */
void help_mostrar(void);

/* Nombre del fichero de banner, en MAYUSCULAS porque asi lo guarda el DOS
 * de Commodore y asi lo manda fileio.c, sin traducir. Lo usa inicio.c. */
#define BANNER_FICHERO "BANNER.INI"

#endif
