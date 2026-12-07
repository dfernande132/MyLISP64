#ifndef PARSER_H
#define PARSER_H

#include "heap_ops.h"

/* =========================================================================
 * MyLISP64 - Parser
 * =========================================================================
 * Construye las celdas del heap a partir de los tokens del lexer.
 *
 * GUARD DE PROFUNDIDAD. ParseExpr() y ParseList() son mutuamente
 * recursivas, y ParseList() se llama a si misma UNA VEZ POR ELEMENTO de
 * la lista (`rest = ParseList()` despues de `first = ParseExpr()`). O
 * sea que la profundidad de recursion de C no depende solo del
 * anidamiento de parentesis: crece tambien con la LONGITUD de cada
 * lista. La pila de HARDWARE del 6502 son 256 bytes fijos, sin guard y
 * sin aviso: al desbordarse pisa direcciones de retorno y el programa
 * salta a memoria basura. De ahi el contador de niveles.
 *
 * MEDIDO sobre los programas LISP del proyecto, simulando el contador
 * tal como esta escrito (cuenta los dos puntos de recursion de
 * ParseList mas la bajada de ParseExpr):
 *
 *     TicTacToe.lsp  33      CAS.lsp        31      DERIVA.lsp  28
 *     SORT.lsp       25      BASIC.lsp      24      ORDEN.lsp   23
 *     test.lsp       23      REGRESS.lsp    21      PCAS.lsp    17
 *
 * Es decir: el programa mas exigente necesita 33 (CAS.LSP, el objetivo
 * del proyecto, 31). Un tope de 32 habria roto TicTacToe por un nivel.
 *
 * TECHO REAL, medido en MEGA65 con Xemu (no re-medido en el C64; es el
 * limite de la pagina 1 del 6502, comun a ambas maquinas):
 *
 *     anidado 40 (contador  80) -> sobrevive
 *     anidado 50 (contador 100) -> CUELGA
 *
 * De ahi sale el numero: el contador tiene que quedarse entre los 33
 * que exige la carga real y los 80 que aguanta la maquina.
 *
 *     33  <---- 55 ----> 80
 *     |          |        |
 *     lo que     tope     ultimo valor
 *     pide       elegido  que sobrevive
 *     TicTacToe
 *
 * 55 deja un 66% de margen por encima de lo que hace falta y un 31% por
 * debajo de lo que se sabe que aguanta. El margen inferior importa: los
 * 80 se midieron llamando a ParseExpr casi desde main(), y en uso real
 * quien llama es load.c, con varios marcos mas ya apilados debajo.
 *
 * Cada nivel cuesta ~8 bytes de cstack (308 bytes a profundidad 38,
 * medido con PDEEP.LSP en MEGA65); el limite del parser NO es el cstack
 * sino la pagina 1 del 6502.
 *
 * SIGUE ABIERTO: un parser a 55 DENTRO de un eval profundo no esta
 * medido.
 * ========================================================================= */

/* Valor por DEFECTO de ParserTope -- ver el razonamiento de arriba. */
#define PROFUNDIDAD_MAXIMA 55

/* El tope efectivo es una VARIABLE, no la constante. Cuesta dos bytes y
 * permite calibrar sin recompilar. */
extern int ParserTope;

/* simbolos especiales, interned una vez por parser_init() */
extern unsigned int SYM_QUOTE;

/* Ademas de internar QUOTE, pone el contador de profundidad a cero --
 * hay que llamarla antes de cada expresion nueva, no solo al arrancar,
 * porque una expresion abortada a medias (por error lexico) puede
 * dejar el contador sin cuadrar. */
void parser_init(void);
void parser_reset_pico(void);

/* ParseExpr consume el token actual (LastType/LastText/...) y construye
 * la celda correspondiente, dejando el lexer posicionado en el token
 * siguiente al terminar. Debe llamarse
 * NextToken() una vez antes de la primera llamada. */
CellIdx ParseExpr(void);

/* ParseList consume tokens hasta encontrar TOK_RPAREN o TOK_EOF,
 * construyendo la lista de pares correspondiente. Asume que el LPAREN
 * inicial ya fue consumido por el llamante. */
CellIdx ParseList(void);

/* cuenta '(' menos ')' en una linea, ignorando lo que haya dentro de
 * strings y comentarios -- usado tanto por el REPL como por LOAD para
 * saber cuando una expresion multilinea esta completa */
int ContarParentesis(const char *s);

/* Diagnostico: profundidad maxima alcanzada desde el ultimo
 * parser_init(). Sirve para CALIBRAR PROFUNDIDAD_MAXIMA con datos en
 * vez de a ojo. */
extern int ParserProfundidadMaxima;

/* Pico de la SESION entera: no lo resetea parser_init(). Es el que sirve
 * para calibrar PROFUNDIDAD_MAXIMA con datos, y el que muestra (STATUS).
 * Solo vuelve a cero con (NEW). */
extern int ParserPicoSesion;

#endif
