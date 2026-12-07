#ifndef COMMANDS_H
#define COMMANDS_H

/* -------------------------------------------------------------------------
 * MyLISP64 - Palabras de comando que se COMPARAN contra la entrada.
 *
 * El buffer de entrada, despues de pasar por petscii_input_to_ascii(),
 * contiene ASCII real, y las palabras de comando tambien son ASCII real.
 * Viven en commands.c, separadas de los mensajes de pantalla, para no
 * mezclar datos que se comparan con texto que se dibuja.
 * ------------------------------------------------------------------- */
extern const char *CMD_BYE;
extern const char *CMD_HELP;
extern const char *CMD_TURBO;
int es_comando_turbo(const char *linea);

/* -------------------------------------------------------------------------
 * es_comando_bye()
 * ---------------------------------------------------------------------
 * Devuelve 1 si la linea (ya en ASCII real) es el comando de salida,
 * comparando SIN distinguir mayusculas de minusculas.
 *
 * Insensible a mayusculas, igual que el propio LENGUAJE: el lexer de
 * MyLISP pasa TODO nombre de simbolo a mayusculas, asi que
 * (defun f (x) ...) y (DEFUN F (X) ...) son el mismo programa.
 *
 * Vive en commands.c, y no en main.c, para mantener juntas las palabras
 * de comando y su comparacion.
 * ------------------------------------------------------------------- */
int es_comando_bye(const char *linea);

/* Igual que es_comando_bye(), para la palabra HELP. Quien la
 * atiende es main.c, no este fichero: commands.c compara, no actua. */
int es_comando_help(const char *linea);

#endif
