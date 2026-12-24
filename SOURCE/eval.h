#ifndef EVAL_H
#define EVAL_H

#include "heap_ops.h"

/* Indices de symtab de los simbolos que eval_init() interna al arrancar
 * (ver NOMBRES_INICIALES en eval.c: mismo orden). */
enum {
    SYM_T = 1, SYM_NIL,
    SYM_PLUS, SYM_MINUS, SYM_TIMES, SYM_DIVIDE,
    SYM_EQUALS, SYM_LT, SYM_GT, SYM_LE, SYM_GE,
    SYM_CAR, SYM_CDR, SYM_CONS, SYM_ATOM, SYM_EQ, SYM_NOT,
    SYM_LIST, SYM_APPEND, SYM_EQUAL, SYM_NULL,
    SYM_EVAL,
    SYM_NUMBERP, SYM_SYMBOLP, SYM_LISTP,
    SYM_PRINT, SYM_DISPLAY, SYM_NEWLINE, SYM_VOID,
    SYM_DIV, SYM_MOD,
    SYM_SYMNAME, SYM_STRLT, SYM_STRCAT,
    SYM_RANDOM, SYM_SEED, SYM_READ, SYM_READLINE, SYM_DIR, SYM_SAVE, SYM_RESTORE
};

extern int EvalError;
extern CellIdx GlobalEnv;
extern CellIdx T_CELL;

void eval_init(void);

/* entorno: lista de frames (Cons), cada frame una lista de ligaduras
   (sym . valor) -- estructura de dos niveles.
   GlobalEnv se crea UNA VEZ y se muta en el sitio (via SetCar) en
   cada DEFINE, nunca se reasigna -- asi las clausuras que capturaron
   el entorno global ven las definiciones posteriores (incluida la
   suya propia, necesario para la recursion). */
CellIdx EnvLookup(CellIdx env, unsigned int symidx);
CellIdx ExtendEnv(CellIdx params, CellIdx args, CellIdx env);
void    DefineGlobal(unsigned int symidx, CellIdx valor);

int IsTruthy(CellIdx v);

/* 1 si v es el simbolo VOID (lo devuelven DISPLAY/NEWLINE) -- el REPL
   y LOAD lo usan para no imprimir el eco del resultado cuando la
   propia forma ya imprimio algo, evitando el doble-print. */
int EsVoid(CellIdx v);

/* Expuestas para el evaluador iterativo (eval_iterativo.c) -- los
   builtins (+, -, =, CAR...) no necesitan un mecanismo de tareas
   propio, se resuelven "de un golpe" una vez los argumentos estan
   evaluados, igual que en el evaluador recursivo. */
int EsBuiltin(unsigned int sym);
CellIdx AplicarBuiltin(unsigned int sym, CellIdx args);

/* Grupo G: sin subexpresiones que evaluar de forma diferida -- se
   resuelven "de un golpe", igual que un builtin. Expuestas para el
   evaluador iterativo. */
CellIdx EvalStatus(void);
CellIdx EvalClean(void);
CellIdx EvalNew(void);
CellIdx EvalSymbols(void);

CellIdx Eval(CellIdx expr, CellIdx env);

#endif
