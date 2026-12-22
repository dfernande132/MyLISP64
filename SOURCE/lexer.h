#ifndef LEXER_H
#define LEXER_H

/* =========================================================================
 * MyLISP64 - Lexer
 * =========================================================================
 * Clasifica los bytes de la linea de entrada (ASCII) en tokens. La
 * traduccion a pantalla ocurre aparte, en fputs_ascii(); el lexer solo
 * ve ASCII.
 * ========================================================================= */

/* SYMLEN y MAXSTRLEN vienen de heap_ops.h, que es donde viven las tablas
 * que dimensionan: tener el mismo limite en dos sitios es una bomba de
 * relojeria. */
#include "heap_ops.h"

#define MAXLEN  500   /* longitud maxima de linea de entrada y buffers */

typedef enum {
    TOK_LPAREN, TOK_RPAREN, TOK_QUOTE, TOK_SYMBOL,
    TOK_INT, TOK_RAT, TOK_FLOAT, TOK_EOF, TOK_ERROR,
    TOK_STRING
} TokenType;

/* --- estado del lexer --- */
#ifdef BUFFERS_ALTOS
#include "ram_alta.h"
#define Line ((char *) LINE_RAM_BASE)   /* RAM alta, ver ram_alta.h */
#else
extern char      Line[MAXLEN + 1];
#endif
extern int       Pos;              /* indice 1-based */
extern TokenType LastType;
extern char      LastText[MAXSTRLEN + 1];
extern long      LastInt;
extern float     LastFloat;
extern long      LastRatNum;
extern long      LastRatDen;

/* Fija Line, reinicia Pos=1 y cachea Len (strlen(Line)) una sola vez --
   sustituye al patron repetido "strcpy(Line,...); Pos=1;" que estaba
   duplicado en repl.c, load.c y los ficheros de test. CurChar() usa el
   Len cacheado en vez de recalcular strlen(Line) en cada llamada (antes
   se recalculaba decenas de veces por cada NextToken()). */
void SetLine(const char *texto);

void NextToken(void);

#endif