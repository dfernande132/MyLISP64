#ifndef PARSER_H
#define PARSER_H

#include "heap_ops.h"

/* =========================================================================
 * MyLISP64 - Parser
 * =========================================================================
 * Construye las celdas del heap a partir de los tokens del lexer.
 *
 * GUARD DE PROFUNDIDAD. ParseExpr() y ParseList() son mutuamente
 * recursivas. ParseList() recorre los elementos de una lista en un BUCLE
 * (desde la 1.1; hasta la 1.0 se llamaba a si misma una vez por
 * elemento), asi que la profundidad de recursion de C depende SOLO del
 * anidamiento de parentesis: una lista de 200 elementos cuesta lo mismo
 * que una de 2. La pila de HARDWARE del 6502 son 256 bytes fijos, sin
 * guard y sin aviso: al desbordarse pisa direcciones de retorno y el
 * programa salta a memoria basura. De ahi el contador de niveles.
 *
 * Cada unidad del contador corresponde a UN marco de llamada:
 *   - '(' en ParseExpr: +1 (la llamada a ParseList),
 *   - cada elemento en ParseList: +1 mientras dura ParseExpr(),
 *   - una comilla: +1 (ParseExpr se llama a si misma).
 * O sea, cada nivel de parentesis cuesta 2 unidades, en cualquier
 * posicion de la lista.
 *
 * CONTADOR SOBRE LOS PROGRAMAS DEL PROYECTO (simulado con un script que
 * reproduce las reglas de arriba y las de la 1.0; NO medido en la
 * maquina):
 *
 *                    1.0 (recursivo)   1.1 (bucle)
 *     TicTacToe.lsp       33              18
 *     CAS.lsp             31              18
 *     DERIVA.lsp          28              14
 *     SORT.lsp            25              14
 *     BASIC.lsp           24              12
 *     ORDEN.lsp           23              12
 *     REGRESS.lsp         23              10
 *     PCAS.lsp            15               9
 *
 * En la 1.0 una lista plana de unos 54 elementos ya superaba el tope de
 * 55 (el contador valia elementos + 2); en la 1.1 cuesta 3 niveles.
 *
 * TECHO REAL, medido en MEGA65 con Xemu con el parser de la 1.0 (no
 * re-medido en el C64; es el limite de la pagina 1 del 6502, comun a
 * ambas maquinas):
 *
 *     anidado 40 (contador  80) -> sobrevive
 *     anidado 50 (contador 100) -> CUELGA
 *
 * Con el bucle cada unidad sigue siendo un marco de llamada, asi que se
 * supone que el techo en unidades es el mismo, pero eso esta sin medir
 * con el parser nuevo.
 *
 * VALOR ACTUAL, 64: PROVISIONAL. Equivale a 32 niveles de parentesis,
 * casi el doble de lo que necesita el programa mas exigente (18) y un 20%
 * por debajo de los 80 que se sabe que sobreviven. Los 80 se midieron
 * llamando a ParseExpr casi desde main(), y en uso real quien llama es
 * load.c, con varios marcos mas apilados debajo. Hay que confirmarlo en
 * el C64 con PDEEP.LSP y PDEEP2.LSP.
 *
 * Cada unidad cuesta ~8 bytes de cstack (308 bytes a profundidad 38,
 * medido con PDEEP.LSP en MEGA65); el limite del parser NO es el cstack
 * sino la pagina 1 del 6502.
 *
 * SIGUE ABIERTO: un parser al tope DENTRO de un eval profundo no esta
 * medido.
 * ========================================================================= */

/* Valor por DEFECTO de ParserTope -- ver el razonamiento de arriba. */
#define PROFUNDIDAD_MAXIMA 64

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
