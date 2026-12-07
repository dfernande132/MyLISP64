#ifndef ERRORES_H
#define ERRORES_H

/* =========================================================================
 * MyLISP64 - Presentacion de mensajes de error
 * =========================================================================
 * UN solo sitio decide como se ve un error. Antes convivian en el mismo
 * binario TRES formas distintas de pintar un error:
 *
 *   1. parser.c y el simbolo no ligado de eval.c/eval_iterativo.c:
 *      mensaje en tinta destacada y tinta final en rojo.
 *   2. main.c (texto sobrante tras la expresion): mensaje en ROJO.
 *   3. La mayoria de los builtins de eval.c: NINGUNA llamada a INK; el
 *      mensaje salia con la tinta que hubiera puesta (COLOR_ENTRADA).
 *
 * Con el tema oscuro (entrada en verde claro) esa diferencia salta a la
 * vista.
 *
 * REGLA UNICA, sin excepciones: todo mensaje de error se pinta en
 * COLOR_ERROR y devuelve la tinta a COLOR_ENTRADA al terminar. Quien
 * quiera avisar de algo llama aqui y no toca INK por su cuenta.
 * ========================================================================= */

/* Mensaje de error suelto, con su salto de linea. */
void mostrar_error(const char *msg);

/* Mensaje de error seguido de un DATO de tiempo de ejecucion (el nombre
 * del simbolo no ligado, el token que fallo). El dato va por
 * fputs_ascii() igual que el mensaje: los dos son ASCII real
 * y se traducen igual. */
void mostrar_error_dato(const char *msg, const char *dato);

#endif
