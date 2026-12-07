#ifndef INPUT_H
#define INPUT_H

#include <stddef.h>

/* -------------------------------------------------------------------------
 * leer_linea()
 * ---------------------------------------------------------------------
 * Lee una linea de teclado tecla a tecla, con GETIN del KERNAL ($FFE4),
 * en vez de fgets()/CHRIN. Necesario porque CHRIN usa el editor de
 * pantalla completo de los CBM (documentado desde el PET/C64): al leer,
 * te deja editar la fila de pantalla entera, sin saber ni importarle que
 * ahi habia un "> " nuestro -- si borras mas de la cuenta con DEL, el
 * cursor invade el prompt, y lo que CHRIN acaba devolviendo es lo que
 * quedo en esa fila de pantalla, no lo que el usuario "queria" escribir.
 *
 * GETIN devuelve una tecla del buffer de teclado sin activar el editor
 * de pantalla -- aqui se gestiona el indice del buffer a mano, así que
 * DEL nunca puede borrar mas alla del principio de lo que el usuario ha
 * escrito (el "> " nunca esta en peligro).
 *
 * destino debe tener sitio para max+1 bytes (incluye el '\0' final).
 * Devuelve la longitud de la linea leida (sin el '\0', sin el RETURN).
 * ------------------------------------------------------------------- */
size_t leer_linea(char *destino, size_t max);

#endif
