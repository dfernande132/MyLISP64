#include <stdio.h>
#include "petscii_display.h"
#include "reu.h"
#include "errores.h"
#include "input.h"
#include "numprint.h"
#include <string.h>
#include "eval.h"
#include "racional.h"
#include "parser.h"
#include "printer.h"
#include "messages.h"
#include "colors.h"
#include "gc.h"
#include "turbo.h"
#include "eval_iterativo.h"
#include "pila_tareas.h"
#include "lexer.h"
#include "entrada_multilinea.h"
#include "io.h"

int EvalError = 0;
CellIdx GlobalEnv;
CellIdx T_CELL;

static unsigned int SYM_T;
static unsigned int SYM_PLUS, SYM_MINUS, SYM_TIMES, SYM_DIVIDE;
static unsigned int SYM_EQUALS, SYM_LT, SYM_GT, SYM_LE, SYM_GE;
/* Grupo A: primitivas de listas */
static unsigned int SYM_CAR, SYM_CDR, SYM_CONS, SYM_ATOM, SYM_EQ, SYM_NOT;
static unsigned int SYM_LIST, SYM_APPEND, SYM_EQUAL, SYM_NULL;
static unsigned int SYM_EVAL;
/* Grupo B: predicados de tipo */
static unsigned int SYM_NUMBERP, SYM_SYMBOLP, SYM_LISTP;
/* Grupo D: entrada/salida */
static unsigned int SYM_PRINT, SYM_DISPLAY, SYM_NEWLINE;
unsigned int SYM_VOID;   /* no static: repl.c/load.c necesitan comprobarlo */
/* Grupo F: aritmetica que falta */
static unsigned int SYM_DIV, SYM_MOD;
/* Grupo E: strings/simbolos */
static unsigned int SYM_SYMNAME, SYM_STRLT, SYM_STRCAT;
/* v1.5 */
static unsigned int SYM_RANDOM, SYM_SEED, SYM_READ, SYM_READLINE;
unsigned int SYM_DIR, SYM_SAVE, SYM_RESTORE;   /* no static: los usa io.c */
/* NOTA: SYM_IF/COND/DEFINE/LAMBDA/LOAD/AND/OR/PROGN/LET/DEFUN/STATUS/
   CLEAN/NEW/SYMBOLS ya NO se declaran aqui -- solo los usaba la
   maquinaria recursiva de formas especiales, ahora borrada porque
   EvalIterativo (eval_iterativo.c) la reimplementa por su cuenta,
   LOAD incluido, con su propio cache de simbolos. */

CellIdx EvalStatus(void);
CellIdx EvalClean(void);
CellIdx EvalNew(void);
CellIdx EvalSymbols(void);
int EsBuiltin(unsigned int sym);
CellIdx AplicarBuiltin(unsigned int sym, CellIdx args);
static CellIdx AppendLists(CellIdx a, CellIdx b);
static int EqualStruct(CellIdx a, CellIdx b);
static int NodeToStr(CellIdx idx, char *out);
static int ObtenerTextoEstricto(CellIdx c, char *out);

/* TRES tipos numericos, no dos: TINT, TFLOAT y TRAT. Si esta funcion
   solo aceptara `TINT || TFLOAT`, un racional quedaria fuera de las
   cuatro operaciones y de los cinco comparadores, y `(+ 1/3 1/3)`
   contestaria "se esperaba entero".

   Fuera del #ifndef de flotantes a proposito: la pertenencia al conjunto
   de los numeros no depende de si el build lleva coma flotante. */
static int EsNumerico(CellIdx c) {
    unsigned char t = GetTag(c);
    return t == TINT || t == TRAT || t == TFLOAT;
}

/* Cero para cualquiera de los tres tipos. Un racional normalizado es cero
   si y solo si su numerador lo es -- el denominador nunca puede serlo. */
static int EsCeroNumerico(CellIdx c) {
    unsigned char t = GetTag(c);
    Racional r;
    if (t == TFLOAT) return GetFloatValue(c) == 0.0f;
    if (!racional_de_celda(c, &r)) return 0;
    return r.num == 0;
}

/* Aritmetica mixta: promociona a float solo cuando hace falta, dejando
   el camino exacto intacto cuando no hay ningun TFLOAT por medio. */
static float ValorComoFloat(CellIdx c) {
    Racional r;
    if (GetTag(c) == TFLOAT) return GetFloatValue(c);
    if (racional_de_celda(c, &r)) return racional_como_float(&r);
    return 0.0f;
}

void eval_init(void) {
    EvalError = 0;
    PilaTareasInit();   /* una sola vez -- EvalIterativo YA NO la llama
                            (romperia las llamadas anidadas de LOAD/EVAL) */
    EvalIterativoReset();   /* invalida la cache de simbolos especiales --
                                imprescindible tras (NEW), que reinterna
                                todo desde cero con indices distintos */

    SYM_T      = InternSym("T");
    InternSym("NIL");   /* NIL tiene que estar internado aunque no se guarde su indice */

    SYM_PLUS   = InternSym("+");
    SYM_MINUS  = InternSym("-");
    SYM_TIMES  = InternSym("*");
    SYM_DIVIDE = InternSym("/");
    SYM_EQUALS = InternSym("=");
    SYM_LT     = InternSym("<");
    SYM_GT     = InternSym(">");
    SYM_LE     = InternSym("<=");
    SYM_GE     = InternSym(">=");

    SYM_CAR    = InternSym("CAR");
    SYM_CDR    = InternSym("CDR");
    SYM_CONS   = InternSym("CONS");
    SYM_ATOM   = InternSym("ATOM");
    SYM_EQ     = InternSym("EQ");
    SYM_NOT    = InternSym("NOT");
    SYM_LIST   = InternSym("LIST");
    SYM_APPEND = InternSym("APPEND");
    SYM_EQUAL  = InternSym("EQUAL");
    SYM_NULL   = InternSym("NULL");

    SYM_EVAL   = InternSym("EVAL");

    SYM_NUMBERP = InternSym("NUMBERP");
    SYM_SYMBOLP = InternSym("SYMBOLP");
    SYM_LISTP   = InternSym("LISTP");

    SYM_PRINT   = InternSym("PRINT");
    SYM_DISPLAY = InternSym("DISPLAY");
    SYM_NEWLINE = InternSym("NEWLINE");
    SYM_VOID    = InternSym("VOID");

    SYM_DIV = InternSym("DIV");
    SYM_MOD = InternSym("MOD");

    SYM_SYMNAME = InternSym("SYMNAME");
    SYM_STRLT   = InternSym("STR<");
    SYM_STRCAT  = InternSym("STRCAT");

    /* v1.5. READ-LINE son 9 letras: caben en SYMLEN (15). */
    SYM_RANDOM   = InternSym("RANDOM");
    SYM_SEED     = InternSym("SEED");
    SYM_READ     = InternSym("READ");
    SYM_READLINE = InternSym("READ-LINE");
    SYM_DIR      = InternSym("DIR");
    SYM_SAVE     = InternSym("SAVE");
    SYM_RESTORE  = InternSym("RESTORE");

    T_CELL = MakeSym(SYM_T);

    /* GlobalEnv se crea UNA VEZ; a partir de aqui solo se muta en el
       sitio (DefineGlobal), nunca se reasigna */
    GlobalEnv = Cons(NIL_CELL, NIL_CELL);
}

int IsTruthy(CellIdx v) {
    return GetTag(v) != TNIL;
}

int EsVoid(CellIdx v) {
    return GetTag(v) == TSYM && GetSymIdx(v) == SYM_VOID;
}

CellIdx EnvLookup(CellIdx env, unsigned int symidx) {
    static CellIdx frame, binding, symcell;
    static char nombre[SYMLEN + 1];

    while (GetTag(env) == TPAIR) {
        frame = GetCar(env);
        while (GetTag(frame) == TPAIR) {
            binding = GetCar(frame);
            symcell = GetCar(binding);
            if (GetTag(symcell) == TSYM && GetSymIdx(symcell) == symidx) {
                return GetCdr(binding);
            }
            frame = GetCdr(frame);
        }
        env = GetCdr(env);
    }
    EvalError = 1;
    SymtabGet(symidx, nombre);
    mostrar_error_dato(MSG_SIMBOLO_NO_LIGADO, nombre);
    return NIL_CELL;
}

CellIdx ExtendEnv(CellIdx params, CellIdx args, CellIdx env) {
    CellIdx frame = NIL_CELL;
    CellIdx binding;

    while (GetTag(params) == TPAIR) {
        if (GetTag(args) != TPAIR) {
            EvalError = 1;
            mostrar_error(MSG_ARGUMENTOS_INCORRECTOS);
            return NIL_CELL;
        }
        binding = Cons(GetCar(params), GetCar(args));
        frame = Cons(binding, frame);
        params = GetCdr(params);
        args = GetCdr(args);
    }
    if (GetTag(args) == TPAIR) {
        EvalError = 1;
        mostrar_error(MSG_ARGUMENTOS_INCORRECTOS);
        return NIL_CELL;
    }
    return Cons(frame, env);
}

/* F1: si el simbolo ya tiene enlace en el marco global se cambia su
   valor (antes se apilaba otro enlace y el viejo no se liberaba nunca).
   F1b: con HeapError activo el valor puede ser NIL_CELL (un constructor
   fallo antes), asi que no se toca nada. */
void DefineGlobal(unsigned int symidx, CellIdx valor) {
    CellIdx frame, binding, nuevo;
    if (HeapError) return;
    for (frame = GetCar(GlobalEnv); GetTag(frame) == TPAIR; frame = GetCdr(frame)) {
        binding = GetCar(frame);
        nuevo = GetCar(binding);
        if (GetTag(nuevo) == TSYM && GetSymIdx(nuevo) == symidx) {
            SetCdr(binding, valor);
            return;
        }
    }
    binding = Cons(MakeSym(symidx), valor);
    nuevo = Cons(binding, GetCar(GlobalEnv));
    if (HeapError) return;
    SetCar(GlobalEnv, nuevo);
}

/* Eval() es un envoltorio de una linea sobre EvalIterativo()
   (eval_iterativo.c), que hace toda la evaluacion con su propia pila de
   tareas: no depende de la pila de C para la recursion.

   LOAD esta en eval_iterativo.c. EvalIterativo no resetea el tope de la
   pila de tareas al reentrar, y eso es lo que permite que LOAD (que
   evalua expresiones del fichero llamando a Eval()) no corrompa nada. */
CellIdx Eval(CellIdx expr, CellIdx env) {
    return EvalIterativo(expr, env);
}

/* (STATUS) -- muestra el estado del heap. */
/* Celdas vivas. En una sola sentencia por operacion: restar dos
 * llamadas a funcion dentro de una misma expresion de 32 bits es
 * exactamente la forma que cc6502 llego a generar mal (visto en MEGA65). */
static unsigned long celdas_vivas(void) {
    unsigned long tope = (unsigned long)HeapNextFree();
    unsigned long libres = (unsigned long)HeapFreeCount();
    return tope - libres;
}

/* (CLEAN) SI imprime, y es deliberado (decision de diseno):
 * el GC automatico es mudo, pero (CLEAN) lo pide el usuario a proposito
 * y quiere ver el resultado. */
static void mostrar_clean(const char *etiqueta) {
    fputs_ascii(etiqueta, stdout);
    print_udec(celdas_vivas());
    fputs_ascii(MSG_CLEAN_CELDAS, stdout);
    print_dec(LiveUsagePercent());
    fputs_ascii("%) nstrs=", stdout);
    print_udec((unsigned long)nstrs);
    putchar('\n');
}

/* 1.1: los comandos que imprimen ellos mismos (STATUS, CLEAN, NEW,
 * SYMBOLS) devuelven VOID, asi que main.c NUNCA les aplica
 * COLOR_RESULTADO -- salian con la tinta que hubiera activa, que al
 * volver del prompt es COLOR_ENTRADA. No era una eleccion: era herencia
 * de estado. Ahora cada uno fija COLOR_INSTRUC al entrar y devuelve la
 * tinta a COLOR_ENTRADA al salir. Se reutiliza COLOR_INSTRUC en vez de un
 * define nuevo -- es la misma categoria que el "cargando..." de load.c. */
CellIdx EvalStatus(void) {
    INK(COLOR_INSTRUC);

    fputs_ascii(MSG_STATUS_HEAP, stdout);
    print_udec((unsigned long)HeapNextFree());
    putchar('/');
    print_udec((unsigned long)MAXCELL);
    fputs_ascii(" (", stdout);
    print_dec(LiveUsagePercent());
    fputs_ascii(MSG_STATUS_VIVAS, stdout);
    print_udec(celdas_vivas());
    fputs_ascii(")", stdout);
    putchar('\n');

    fputs_ascii(MSG_STATUS_SIMBOLOS, stdout);
    print_udec((unsigned long)nsyms);
    putchar('/');
    print_udec((unsigned long)MAXSYM);
    putchar('\n');

    fputs_ascii(MSG_STATUS_STRINGS, stdout);
    print_udec((unsigned long)nstrs);
    putchar('/');
    print_udec((unsigned long)MAXSTR);
    putchar('\n');

    /* Velocidad MEDIDA (~0,1 s), no leida: en modo Manual no hay registro. */
    fputs_ascii(MSG_CPU_ESTADO, stdout);
    print_udec((unsigned long)cpu_mhz());
    fputs_ascii(MSG_CPU_MHZ, stdout);
    putchar('\n');

    /* El GC es mudo por decision (ver EvalClean). Esta linea es lo unico
     * que lo hace visible. */
    fputs_ascii(MSG_STATUS_GC, stdout);
    print_udec((unsigned long)GCVeces);
    fputs_ascii(MSG_STATUS_GC_ULTIMA, stdout);
    print_dec(GCUltimaRecuperadas);
    putchar('\n');

    /* Picos de las CUATRO rutas de profundidad acotada del interprete.
     * Los tres primeros son recursion de C (pila hardware); el cuarto
     * es la pila de tareas en la REU, que no toca la pila de C. Se
     * imprimen juntos porque juntos son la respuesta a "que tope hay
     * que poner", y sueltos no dicen nada. */
    fputs_ascii(MSG_STATUS_PICOS, stdout);
    print_udec((unsigned long)ParserPicoSesion);
    fputs_ascii("/", stdout);
    print_udec((unsigned long)ParserTope);
    fputs_ascii(" print ", stdout);
    print_udec((unsigned long)PrinterProfundidadMaxima);
    /* Pantalla de 40 columnas: la linea entera mide ~51 caracteres.
     * Se parte aqui en dos, sin cambiar ni los textos ni el orden. */
    putchar('\n');
    fputs_ascii("      ", stdout);
    fputs_ascii(" eval ", stdout);
    print_udec((unsigned long)EvalProfundidadMaxima);
    fputs_ascii("/", stdout);
    print_udec((unsigned long)EvalTope);
    fputs_ascii(MSG_STATUS_TAREAS, stdout);
    print_udec((unsigned long)PilaTareasProfundidadMaxima);
    fputs_ascii("/", stdout);
    print_udec((unsigned long)MAX_TAREAS_REU);
    putchar('\n');

#ifdef PERFIL
    {
        extern unsigned long perfil_disco, perfil_lineas, perfil_fetch,
                             perfil_stash, perfil_gc, perfil_gc_n;
        extern unsigned long perfil_jiffies(void);
        fputs_ascii("jiffies tot ", stdout); print_udec(perfil_jiffies());
        fputs_ascii(" disco ", stdout);      print_udec(perfil_disco);
        fputs_ascii(" gc ", stdout);         print_udec(perfil_gc);
        putchar('\n');
        fputs_ascii("lineas ", stdout);      print_udec(perfil_lineas);
        fputs_ascii(" gc# ", stdout);        print_udec(perfil_gc_n);
        fputs_ascii(" f/s ", stdout);        print_udec(perfil_fetch);
        fputs_ascii("/", stdout);            print_udec(perfil_stash);
        putchar('\n');
        {
            extern unsigned long perfil_leer, perfil_parse, perfil_eval,
                                 perfil_print, perfil_gcchk, perfil_lex, perfil_reu;
            fputs_ascii("lee ", stdout);   print_udec(perfil_leer);
            fputs_ascii(" par ", stdout);  print_udec(perfil_parse);
            fputs_ascii(" ev ", stdout);   print_udec(perfil_eval);
            putchar('\n');
            fputs_ascii("prt ", stdout);   print_udec(perfil_print);
            fputs_ascii(" gcq ", stdout);  print_udec(perfil_gcchk);
            putchar('\n');
            fputs_ascii("lex ", stdout);   print_udec(perfil_lex);
            fputs_ascii(" reu ", stdout);  print_udec(perfil_reu);
            putchar('\n');
        }
    }
#endif

    INK(COLOR_ENTRADA);
    return MakeSym(SYM_VOID);
}


CellIdx EvalClean(void) {
    INK(COLOR_INSTRUC);
    /* Imprime antes y despues A PROPOSITO. El GC automatico es mudo --
     * ni el del REPL ni el de LOAD dicen nada-- pero (CLEAN) lo teclea
     * el usuario para ver el efecto, asi que callarse seria dejarle sin
     * respuesta.
     *
     * Celdas VIVAS ademas del porcentaje: con MAXCELL=32768 un 1% son
     * 327 celdas, y todo lo que hay por debajo se ve como "0%". El
     * porcentaje sirve para el umbral del GC; para mirar con los ojos
     * hace falta el numero. */
    mostrar_clean(MSG_CLEAN_ANTES);
    CollectGarbage(T_CELL, GlobalEnv);
    mostrar_clean(MSG_CLEAN_DESPUES);
    INK(COLOR_ENTRADA);
    return MakeSym(SYM_VOID);
}

/* (NEW) -- reinicia TODO (heap, simbolos, GlobalEnv) pidiendo
   confirmacion primero. Reinterna los simbolos builtin justo despues
   de resetear nsyms -- por eso llamamos a los tres init en el mismo orden que al arrancar. */
/* El teclado manda PETSCII, no ASCII (el teclado del C64 no es ASCII): sin
 * traducir, una 's' pulsada no coincide con el literal 's'. Es la misma
 * conversion que hace el REPL en main.c, reducida a un caracter. */
static void petscii_input_to_ascii_confirm(char *buf) {
    unsigned char c = (unsigned char)buf[0];
    if (c >= 65 && c <= 90)        buf[0] = (char)(c + 32);
    else if (c >= 193 && c <= 218) buf[0] = (char)(c - 128);
}

/* Estado como recien arrancado: (NEW) y RESTORE con imagen corrupta. */
void EvalReiniciar(void) {
    heap_ops_init();
    parser_init();
    parser_reset_pico();   /* (NEW) rearranca: los picos de la sesion
                              anterior ya no describen nada */
    eval_init();
}

/* Tras RESTORE: GlobalEnv y T_CELL ya vienen de la imagen. Hay que
 * invalidar la cache de simbolos del evaluador y comprobar que los indices
 * de los simbolos propios coinciden con los de esta compilacion (una imagen
 * de otra version podria traerlos en otro orden). 1 = todo en orden. */
int EvalEnlazar(void) {
    PilaTareasInit();
    EvalIterativoReset();
    return InternSym("T") == SYM_T && InternSym("STRCAT") == SYM_STRCAT &&
           InternSym("READ-LINE") == SYM_READLINE &&
           InternSym("RESTORE") == SYM_RESTORE;
}

CellIdx EvalNew(void) {
    char confirm[16];

    INK(COLOR_INSTRUC);
    fputs_ascii(MSG_NEW_CONFIRMAR, stdout);
    /* La respuesta la escribe el usuario: su tinta, no la del programa. */
    INK(COLOR_ENTRADA);
    /* leer_linea() (input.c) en vez de fgets(): fgets acaba en CHRIN,
     * que activa el editor de pantalla completo de los CBM y deja
     * borrar por encima del prompt. Es lo mismo que hace el REPL. */
    leer_linea(confirm, sizeof(confirm) - 1);
    petscii_input_to_ascii_confirm(confirm);
    if (confirm[0] == 's' || confirm[0] == 'S' ||
        confirm[0] == 'y' || confirm[0] == 'Y') {
        INK(COLOR_INSTRUC);
        fputs_ascii(MSG_NEW_REINICIANDO, stdout);
        putchar('\n');
        EvalReiniciar();
    } else {
        INK(COLOR_INSTRUC);
        fputs_ascii(MSG_NEW_CANCELADO, stdout);
        putchar('\n');
    }
    INK(COLOR_ENTRADA);
    return MakeSym(SYM_VOID);
}

/* (SYMBOLS) -- lista los simbolos definidos por el usuario (los que
   estan ligados en GlobalEnv) -- NO los builtins/formas especiales,
   que no viven ahi, se reconocen por comparacion directa en Eval. */
CellIdx EvalSymbols(void) {
    CellIdx frame = GetCar(GlobalEnv);
    CellIdx binding, symcell;
    char nombre[SYMLEN + 1];

    INK(COLOR_INSTRUC);
    while (GetTag(frame) == TPAIR) {
        binding = GetCar(frame);
        symcell = GetCar(binding);
        if (GetTag(symcell) == TSYM) {
            SymtabGet(GetSymIdx(symcell), nombre);
            fputs_ascii(nombre, stdout);
            putchar('\n');
        }
        frame = GetCdr(frame);
    }
    INK(COLOR_ENTRADA);
    return MakeSym(SYM_VOID);
}

/* --- v1.5: numeros aleatorios ---
   xorshift32 (Marsaglia). Mismo algoritmo y misma semilla inicial que WIN y
   Next, para que una secuencia con semilla fija sea reproducible entre
   ports. Solo se usan ^, <<, >> y % sobre unsigned long; ninguna
   comparacion de orden de 32 bits. Vector comun: (SEED 1) y tres
   (RANDOM 100) -> 69, 89, 61. */
#define SEMILLA_INICIAL 2463534242UL
static unsigned long rng_estado = SEMILLA_INICIAL;   /* nunca 0 */

static unsigned long RngSiguiente(void) {
    unsigned long x = rng_estado;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_estado = x;
    return x;
}

/* --- v1.5: (READ) y (READ-LINE) leen SIEMPRE del teclado --- */

/* Definido en main.c (frontera de entrada: PETSCII -> ASCII). */
extern int leer_teclado(char *destino, int max);

static void read_anunciar(int continuando) {
    INK(COLOR_PROMPT);
    fputs_ascii(continuando ? MSG_PROMPT_CONTINUA : MSG_PROMPT_READ, stdout);
    INK(COLOR_ENTRADA);
}

static void read_largo(void) {
    mostrar_error(MSG_EXPRESION_LARGA);
}

/* (READ-LINE): texto libre -> lista de palabras, sin pasar por el lexer.
   Separadores: espacio y , . ; : ! ? " ( ). Palabra de 1-9 cifras con '-'
   opcional -> entero; otra cosa -> simbolo en mayusculas (a-z) truncado a
   SYMLEN. Se recorre de DERECHA A IZQUIERDA consando por delante: sin
   arrays auxiliares (WIN gasta ~1 KB de pila en ellos; aqui no hay). */
static int es_sep_rl(char c) {
    return c == ' ' || c == ',' || c == '.' || c == ';' || c == ':' ||
           c == '!' || c == '?' || c == '"' || c == '(' || c == ')';
}

static CellIdx LineaALista(const char *linea) {
    int i = (int)strlen(linea), fin, ini, len, j, d0, esnum;
    long v;
    char pal[SYMLEN + 1];
    char c;
    CellIdx lista = NIL_CELL, elem;

    while (i > 0) {
        while (i > 0 && es_sep_rl(linea[i - 1])) i--;
        if (i == 0) break;
        fin = i;
        while (i > 0 && !es_sep_rl(linea[i - 1])) i--;
        ini = i;
        len = fin - ini;
        d0 = (linea[ini] == '-') ? 1 : 0;
        esnum = (len - d0 >= 1 && len - d0 <= 9);
        for (j = ini + d0; esnum && j < fin; j++)
            if (linea[j] < '0' || linea[j] > '9') esnum = 0;
        if (esnum) {
            v = 0;
            for (j = ini + d0; j < fin; j++) v = v * 10 + (linea[j] - '0');
            if (d0) v = -v;
            elem = MakeInt(v);
        } else {
            if (len > SYMLEN) len = SYMLEN;
            for (j = 0; j < len; j++) {
                c = linea[ini + j];
                pal[j] = (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
            }
            pal[len] = '\0';
            elem = MakeSym(InternSym(pal));
        }
        lista = Cons(elem, lista);
        if (HeapError) break;
    }
    return lista;
}

int EsBuiltin(unsigned int sym) {
    return sym == SYM_PLUS || sym == SYM_MINUS || sym == SYM_TIMES ||
           sym == SYM_DIVIDE || sym == SYM_EQUALS || sym == SYM_LT ||
           sym == SYM_GT || sym == SYM_LE || sym == SYM_GE ||
           sym == SYM_CAR || sym == SYM_CDR || sym == SYM_CONS ||
           sym == SYM_ATOM || sym == SYM_EQ || sym == SYM_NOT ||
           sym == SYM_LIST || sym == SYM_APPEND || sym == SYM_EQUAL ||
           sym == SYM_NULL || sym == SYM_EVAL ||
           sym == SYM_NUMBERP || sym == SYM_SYMBOLP || sym == SYM_LISTP ||
           sym == SYM_PRINT || sym == SYM_DISPLAY || sym == SYM_NEWLINE ||
           sym == SYM_DIV || sym == SYM_MOD ||
           sym == SYM_SYMNAME || sym == SYM_STRLT || sym == SYM_STRCAT ||
           sym == SYM_RANDOM || sym == SYM_SEED || sym == SYM_READ ||
           sym == SYM_READLINE || sym == SYM_DIR || sym == SYM_SAVE ||
           sym == SYM_RESTORE;
}

#define OP_SUMA  0
#define OP_RESTA 1
#define OP_MULT  2
#define OP_DIV   3

/* -------------------------------------------------------------------------
 * ARITMETICA
 * -------------------------------------------------------------------------
 * Antes habia DOS dominios: entero (long) y flotante, calculados en
 * paralelo, y al final se elegia uno segun si habia aparecido algun
 * TFLOAT. Los racionales no participaban en ninguno de los dos.
 *
 * Ahora los dominios siguen siendo dos, pero el exacto ya no es "long":
 * es un Racional (num, den), del que el entero es el caso den == 1. Eso
 * hace que mezclar enteros y racionales no necesite ni un caso especial.
 * La eleccion final es la misma de siempre: si aparecio un TFLOAT gana el
 * flotante; si no, gana el exacto.
 *
 * Se sigue calculando el flotante EN PARALELO, aunque casi nunca se use,
 * por una razon concreta: el TFLOAT puede aparecer en el ultimo argumento
 * -- `(+ 1/3 1/3 0.5)` -- y sin llevarlo al dia habria que recorrer los
 * argumentos dos veces o guardarlos.
 *
 * DESBORDAMIENTO: el acumulador exacto puede desbordar. Se ANOTA y no se
 * aborta en el acto, porque si al final la operacion resulta ser flotante
 * el resultado exacto se descarta y no habia error que dar. Solo se
 * levanta `ERR: desbordamiento` si el resultado que se va a devolver es
 * el exacto.
 * ------------------------------------------------------------------------- */

/* Deja en 'r' el valor exacto de la celda y devuelve 1; 0 si la celda no
 * es TINT ni TRAT (o sea: es TFLOAT, o no es un numero). */
static int ValorExacto(CellIdx c, Racional *r) {
    return racional_de_celda(c, r);
}

/* Construye la celda del resultado, o levanta el error si el acumulador
 * exacto se paso de rango por el camino. Un solo sitio para las dos
 * funciones de abajo, que si no repetirian esta decision cuatro veces. */
static CellIdx CerrarResultado(int hayFloat, float facc,
                               const Racional *exacto, int desbordo) {
    if (hayFloat) {
        return MakeFloat(facc);
    }
    if (desbordo) {
        EvalError = 1;
        mostrar_error(MSG_DESBORDAMIENTO);
        return NIL_CELL;
    }
    return racional_a_celda(exacto);
}

/* +  y  x  recorren TODOS los argumentos desde el principio, sin
   tratamiento especial del primero -- comparten esta funcion, solo
   cambia el operador (suma/producto) y el valor inicial. */
static CellIdx AritAcumulativa(CellIdx args, int op) {
    Racional acc;
    Racional v;
    Racional tmp;
    int desbordo = 0;
    int ok;
    float facc = (op == OP_MULT) ? 1.0f : 0.0f;
    int hayFloat = 0;

    acc.num = (op == OP_MULT) ? 1 : 0;
    acc.den = 1;

    while (GetTag(args) == TPAIR) {
        CellIdx c = GetCar(args);

        if (!EsNumerico(c)) {
            EvalError = 1;
            mostrar_error(MSG_ESPERABA_ENTERO);
            return NIL_CELL;
        }

        if (GetTag(c) == TFLOAT) {
            float f = GetFloatValue(c);
            hayFloat = 1;
            if (op == OP_MULT) facc *= f; else facc += f;
            args = GetCdr(args);
            continue;
        }

        if (!ValorExacto(c, &v)) {
            EvalError = 1;
            mostrar_error(MSG_ESPERABA_ENTERO);
            return NIL_CELL;
        }

        /* El flotante en paralelo, por si un TFLOAT aparece mas adelante */
        {
            float fv = racional_como_float(&v);
            if (op == OP_MULT) facc *= fv; else facc += fv;
        }

        if (!desbordo) {
            if (op == OP_MULT) {
                ok = racional_multiplicar(&acc, &v, &tmp);
            } else {
                ok = racional_sumar(&acc, &v, &tmp);
            }
            if (ok) acc = tmp; else desbordo = 1;
        }

        args = GetCdr(args);
    }

    return CerrarResultado(hayFloat, facc, &acc, desbordo);
}

/* -  y  /  tratan el primer argumento aparte (para la negacion/
   division unaria) y luego recorren el resto -- comparten esta
   funcion, solo cambia el operador (resta/division). */
static CellIdx AritConPrimero(CellIdx args, int op) {
    CellIdx primero, resto;
    Racional acc;
    Racional v;
    Racional tmp;
    int desbordo = 0;
    int ok;
    float facc = 0.0f;
    int hayFloat = 0;

    if (GetTag(args) != TPAIR) {
        EvalError = 1;
        mostrar_error(MSG_REQUIERE_ARGUMENTOS);
        return NIL_CELL;
    }
    primero = GetCar(args);
    resto = GetCdr(args);

    if (!EsNumerico(primero)) {
        EvalError = 1;
        mostrar_error(MSG_ESPERABA_ENTERO);
        return NIL_CELL;
    }

    acc.num = 0;
    acc.den = 1;
    if (GetTag(primero) == TFLOAT) {
        hayFloat = 1;
        facc = GetFloatValue(primero);
    } else
    {
        if (!ValorExacto(primero, &acc)) {
            EvalError = 1;
            mostrar_error(MSG_ESPERABA_ENTERO);
            return NIL_CELL;
        }
        facc = racional_como_float(&acc);
    }

    if (op == OP_RESTA && GetTag(resto) != TPAIR) {
        /* negacion unaria: solo para resta con un solo argumento --
           (/ x) con un solo argumento cae en el bucle de abajo, que
           no hace nada, y devuelve x sin cambios (igual que antes) */
        if (hayFloat) return MakeFloat(-facc);
        acc.num = -acc.num;
        return racional_a_celda(&acc);
    }

    while (GetTag(resto) == TPAIR) {
        CellIdx c = GetCar(resto);

        if (!EsNumerico(c)) {
            EvalError = 1;
            mostrar_error(MSG_ESPERABA_ENTERO);
            return NIL_CELL;
        }

        if (op == OP_DIV && EsCeroNumerico(c)) {
            EvalError = 1;
            mostrar_error(MSG_DIVISION_CERO);
            return NIL_CELL;
        }

        if (GetTag(c) == TFLOAT) {
            float f = GetFloatValue(c);
            hayFloat = 1;
            if (op == OP_DIV) facc /= f; else facc -= f;
            resto = GetCdr(resto);
            continue;
        }

        if (!ValorExacto(c, &v)) {
            EvalError = 1;
            mostrar_error(MSG_ESPERABA_ENTERO);
            return NIL_CELL;
        }

        {
            float fv = racional_como_float(&v);
            if (op == OP_DIV) facc /= fv; else facc -= fv;
        }

        if (!desbordo) {
            if (op == OP_DIV) {
                ok = racional_dividir(&acc, &v, &tmp);
            } else {
                ok = racional_restar(&acc, &v, &tmp);
            }
            if (ok) acc = tmp; else desbordo = 1;
        }

        resto = GetCdr(resto);
    }

    return CerrarResultado(hayFloat, facc, &acc, desbordo);
}


CellIdx AplicarBuiltin(unsigned int sym, CellIdx args) {
    if (sym == SYM_PLUS)   return AritAcumulativa(args, OP_SUMA);
    if (sym == SYM_TIMES)  return AritAcumulativa(args, OP_MULT);
    if (sym == SYM_MINUS)  return AritConPrimero(args, OP_RESTA);
    if (sym == SYM_DIVIDE) return AritConPrimero(args, OP_DIV);

    /* --- Grupo A: primitivas de listas --- */

    if (sym == SYM_CAR || sym == SYM_CDR) {
        /* v1.5: (CAR NIL) y (CDR NIL) -> NIL. (CAR 5) sigue siendo error. */
        if (GetTag(GetCar(args)) == TNIL) return NIL_CELL;
        if (GetTag(GetCar(args)) != TPAIR) {
            EvalError = 1;
            mostrar_error(MSG_REQUIERE_LISTA);
            return NIL_CELL;
        }
        return (sym == SYM_CAR) ? GetCar(GetCar(args)) : GetCdr(GetCar(args));
    }

    if (sym == SYM_CONS) {
        return Cons(GetCar(args), GetCar(GetCdr(args)));
    }

    if (sym == SYM_ATOM) {
        return (GetTag(GetCar(args)) == TPAIR) ? NIL_CELL : T_CELL;
    }

    if (sym == SYM_EQ) {
        CellIdx a = GetCar(args);
        CellIdx b = GetCar(GetCdr(args));
        if (a == b) return T_CELL;
        if (GetTag(a) == TSYM && GetTag(b) == TSYM &&
            GetSymIdx(a) == GetSymIdx(b)) {
            return T_CELL;
        }
        return NIL_CELL;
    }

    if (sym == SYM_NOT) {
        return IsTruthy(GetCar(args)) ? NIL_CELL : T_CELL;
    }

    if (sym == SYM_LIST) {
        /* args ya es la lista de argumentos evaluados: LIST es la
           identidad sobre esa lista */
        return args;
    }

    if (sym == SYM_APPEND) {
        return AppendLists(GetCar(args), GetCar(GetCdr(args)));
    }

    if (sym == SYM_EQUAL) {
        return EqualStruct(GetCar(args), GetCar(GetCdr(args))) ? T_CELL : NIL_CELL;
    }

    if (sym == SYM_NULL) {
        return (GetTag(GetCar(args)) == TNIL) ? T_CELL : NIL_CELL;
    }

    if (sym == SYM_EVAL) {
        /* (EVAL expr) -- el argumento ya viene evaluado una vez (es
           el dato-expresion); lo evaluamos otra vez en GlobalEnv para
           metaprogramacion: construir expresiones como datos y
           evaluarlas despues */
        return Eval(GetCar(args), GlobalEnv);
    }

    /* --- Grupo B: predicados de tipo --- */

    if (sym == SYM_NUMBERP) {
        unsigned char t = GetTag(GetCar(args));
        return (t == TINT || t == TRAT || t == TFLOAT) ? T_CELL : NIL_CELL;
    }

    if (sym == SYM_SYMBOLP) {
        return (GetTag(GetCar(args)) == TSYM) ? T_CELL : NIL_CELL;
    }

    if (sym == SYM_LISTP) {
        unsigned char t = GetTag(GetCar(args));
        return (t == TPAIR || t == TNIL) ? T_CELL : NIL_CELL;
    }

    /* --- Grupo D: entrada/salida ---
       DISPLAY/NEWLINE devuelven el simbolo VOID, que el REPL y LOAD
       reconocen para no imprimir el eco del resultado (evita el
       doble-print cuando la propia forma ya imprimio algo). */

    if (sym == SYM_PRINT) {
        /* (PRINT expr) imprime y devuelve el mismo valor, util para
           trazas de depuracion dentro de recursion */
        INK(COLOR_RESULTADO);
        PrintExpr(GetCar(args));
        putchar('\n');
        return GetCar(args);
    }

    if (sym == SYM_DISPLAY) {
        /* igual que PrintExpr tipo por tipo, salvo que TSTRING se
           muestra sin comillas -- por eso no reutilizamos PrintExpr
           directamente para ese caso */
        CellIdx val = GetCar(args);
        INK(COLOR_RESULTADO);
        if (GetTag(val) == TSTRING) {
            char texto[MAXSTRLEN + 1];
            StrtabGet(GetStrIdx(val), texto);
            fputs_ascii(texto, stdout);
        } else {
            PrintExpr(val);
        }
        return MakeSym(SYM_VOID);
    }

    if (sym == SYM_NEWLINE) {
        putchar('\n');
        return MakeSym(SYM_VOID);
    }

    /* --- Grupo F: aritmetica entera que faltaba --- */

    if (sym == SYM_DIV || sym == SYM_MOD) {
        long a, b;
        if (GetTag(GetCar(args)) != TINT || GetTag(GetCar(GetCdr(args))) != TINT) {
            EvalError = 1;
            mostrar_error(MSG_ESPERABA_ENTERO);
            return MakeInt(0);
        }
        a = GetIntValue(GetCar(args));
        b = GetIntValue(GetCar(GetCdr(args)));
        if (b == 0) {
            EvalError = 1;
            mostrar_error(MSG_DIVISION_CERO);
            return MakeInt(0);
        }
        return MakeInt((sym == SYM_DIV) ? (a / b) : (a % b));
    }

    /* --- Grupo E: strings/simbolos --- */

    if (sym == SYM_SYMNAME) {
        char nombre[SYMLEN + 1];
        if (GetTag(GetCar(args)) != TSYM) {
            EvalError = 1;
            mostrar_error(MSG_ESPERABA_SIMBOLO);
            return NIL_CELL;
        }
        SymtabGet(GetSymIdx(GetCar(args)), nombre);
        return MakeString(nombre);
    }

    if (sym == SYM_STRLT) {
        char sa[MAXSTRLEN + 1];
        char sb[MAXSTRLEN + 1];

        if (!ObtenerTextoEstricto(GetCar(args), sa) ||
            !ObtenerTextoEstricto(GetCar(GetCdr(args)), sb)) {
            EvalError = 1;
            mostrar_error(MSG_ESPERABA_SIMBOLO);
            return NIL_CELL;
        }
        return (strcmp(sa, sb) < 0) ? T_CELL : NIL_CELL;
    }

    if (sym == SYM_STRCAT) {
        char sa[MAXSTRLEN + 1];
        char sb[MAXSTRLEN + 1];
        char resultado[2 * (MAXSTRLEN + 1)];

        if (!NodeToStr(GetCar(args), sa) || !NodeToStr(GetCar(GetCdr(args)), sb)) {
            EvalError = 1;
            mostrar_error(MSG_ESPERABA_SIMBOLO);
            return NIL_CELL;
        }
        strcpy(resultado, sa);
        strcat(resultado, sb);
        if ((int)strlen(resultado) > MAXSTRLEN) {
            resultado[MAXSTRLEN] = '\0';
        }
        return MakeString(resultado);
    }

    /* --- v1.5: RANDOM, SEED, READ, READ-LINE --- */

    /* (RANDOM n): entero en [0, n-1], n entero 1..2147483647. n > 0 se
       comprueba como n != 0 y bit de signo a 0, sin comparar longs. */
    if (sym == SYM_RANDOM) {
        CellIdx a = GetCar(args);
        unsigned long n = 0;
        if (GetTag(a) == TINT) n = (unsigned long)GetIntValue(a);
        if (n == 0 || (n & 0x80000000UL) != 0) {
            EvalError = 1;
            mostrar_error(MSG_RANDOM_RANGO);
            return NIL_CELL;
        }
        return MakeInt((long)(RngSiguiente() % n));
    }

    /* (SEED n): fija la semilla; 0 se sustituye por 1 (xorshift se
       quedaria atascado en 0). */
    if (sym == SYM_SEED) {
        CellIdx a = GetCar(args);
        unsigned long s;
        if (GetTag(a) != TINT) {
            EvalError = 1;
            mostrar_error(MSG_ESPERABA_ENTERO);
            return NIL_CELL;
        }
        s = (unsigned long)GetIntValue(a);
        rng_estado = (s != 0) ? s : 1;
        return MakeSym(SYM_VOID);
    }

    /* (READ): una S-expresion del teclado (prompt "? ", multilinea), sin
       evaluar. SIEMPRE del teclado, tambien dentro de LOAD. Reutiliza el
       lexer y su buffer: es seguro porque la expresion en curso ya esta
       construida en el heap. Las lineas de solo comentario se saltan. */
    if (sym == SYM_READ) {
        CellIdx dato;
        for (;;) {
            if (LeerExpresionCompleta(leer_teclado, NULL, read_anunciar,
                                      read_largo) != 1) {
                EvalError = 1;
                mostrar_error(MSG_FIN_ENTRADA);
                return NIL_CELL;
            }
            ErrorFlag = 0;
            NextToken();
            if (LastType != TOK_EOF) break;
        }
        dato = ParseExpr();
        if (HeapError) return NIL_CELL;      /* lo trata quien llamo a Eval */
        if (ErrorFlag) { EvalError = 1; return NIL_CELL; }
        if (LastType != TOK_EOF) {
            EvalError = 1;
            mostrar_error_dato(MSG_ERROR_LEXICO, LastText);
            return NIL_CELL;
        }
        return dato;
    }

    /* (READ-LINE): una linea de texto libre del teclado (prompt "? ") como
       lista de palabras; vacia -> NIL. Usa el buffer Line del lexer. */
    if (sym == SYM_READLINE) {
        read_anunciar(0);
        leer_teclado(Line, MAXLEN);
        return LineaALista(Line);
    }

    /* v1.5: DIR, SAVE, RESTORE -- una sola puerta (io.c) */
    if (sym == SYM_DIR || sym == SYM_SAVE || sym == SYM_RESTORE) {
        return IoBuiltin(sym, args);
    }

    /* --- comparadores: binarios, no variadicos --- */
    if (GetTag(args) != TPAIR || GetTag(GetCdr(args)) != TPAIR) {
        EvalError = 1;
        mostrar_error(MSG_ARGUMENTOS_INCORRECTOS);
        return NIL_CELL;
    }
    {
        int cmp;
        CellIdx ca = GetCar(args);
        CellIdx cb = GetCar(GetCdr(args));

        /* Comprobacion de tipo que ANTES no existia: se llamaba a
           GetIntValue() sobre lo que viniera, asi que (< 'A 3) leia el
           indice de simbolo como si fuera un entero y devolvia algo. */
        if (!EsNumerico(ca) || !EsNumerico(cb)) {
            EvalError = 1;
            mostrar_error(MSG_ESPERABA_ENTERO);
            return NIL_CELL;
        }

        if (GetTag(ca) == TFLOAT || GetTag(cb) == TFLOAT) {
            float a = ValorComoFloat(ca);
            float b = ValorComoFloat(cb);
            cmp = (a < b) ? -1 : (a > b ? 1 : 0);
        } else
        {
            /* Comparacion EXACTA por producto cruzado, sin pasar por
               coma flotante: (= 1/3 0.3333) tiene que dar NIL, y
               convertir a float para comparar lo haria dar T. Si el
               producto cruzado desborda se avisa en vez de caer a float
               en silencio -- un comparador que a veces es exacto y a
               veces no es peor que uno que se queja. */
            Racional a, b;
            int signo;

            if (!racional_de_celda(ca, &a) || !racional_de_celda(cb, &b)) {
                EvalError = 1;
                mostrar_error(MSG_ESPERABA_ENTERO);
                return NIL_CELL;
            }
            if (!racional_comparar(&a, &b, &signo)) {
                EvalError = 1;
                mostrar_error(MSG_DESBORDAMIENTO);
                return NIL_CELL;
            }
            cmp = signo;
        }

        if (sym == SYM_EQUALS) return (cmp == 0) ? T_CELL : NIL_CELL;
        if (sym == SYM_LT)     return (cmp < 0)  ? T_CELL : NIL_CELL;
        if (sym == SYM_GT)     return (cmp > 0)  ? T_CELL : NIL_CELL;
        if (sym == SYM_LE)     return (cmp <= 0) ? T_CELL : NIL_CELL;
        return (cmp >= 0) ? T_CELL : NIL_CELL;   /* solo puede ser SYM_GE aqui */
    }
}

/* Convierte una celda a su representacion textual, para STRCAT.
   TSTRING, TSYM, TNIL, TINT, TRAT soportados; el resto (incluido
   TFLOAT) da error. 'out' debe
   tener espacio para al menos MAXSTRLEN+1 bytes. */
/* Extraccion de texto ESTRICTA (solo TSTRING/TSYM) para STR< -- a
   diferencia de NodeToStr, que abajo tambien acepta NIL/TINT/TRAT
   para STRCAT. Distintas de proposito: STR< exige simbolo/string,
   STRCAT acepta cualquier atomo convertible a texto. */
static int ObtenerTextoEstricto(CellIdx c, char *out) {
    if (GetTag(c) == TSTRING) { StrtabGet(GetStrIdx(c), out); return 1; }
    if (GetTag(c) == TSYM) { SymtabGet(GetSymIdx(c), out); return 1; }
    return 0;
}

/* Sustituye a sprintf("%ld"), que arrastraria el formateador completo
 * de printf, que este proyecto evita. Escribe el numero en 'out' y devuelve el puntero al '\0'
 * final, para poder encadenar (el caso TRAT escribe num, '/', den). */
static char *long_a_texto(long v, char *out) {
    char digitos[11];
    int i = 0;
    unsigned long u;

    if (v < 0) { *out++ = '-'; u = (unsigned long)(-v); }
    else        { u = (unsigned long)v; }

    if (u == 0) { *out++ = '0'; *out = '\0'; return out; }
    while (u > 0 && i < (int)sizeof(digitos)) {
        digitos[i++] = (char)('0' + (u % 10));
        u /= 10;
    }
    while (i > 0) *out++ = digitos[--i];
    *out = '\0';
    return out;
}

static int NodeToStr(CellIdx idx, char *out) {
    switch (GetTag(idx)) {
        case TSTRING:
            StrtabGet(GetStrIdx(idx), out);
            return 1;
        case TSYM:
            SymtabGet(GetSymIdx(idx), out);
            return 1;
        case TNIL:
            strcpy(out, "NIL");
            return 1;
        case TINT:
            long_a_texto(GetIntValue(idx), out);
            return 1;
        case TRAT: {
            CellIdx inner = GetCar(idx);
            char *p = long_a_texto(GetIntValue(GetCar(inner)), out);
            *p++ = '/';
            long_a_texto(GetIntValue(GetCdr(inner)), p);
            return 1;
        }
        default:
            return 0;
    }
}

/* ITERATIVA. Una version recursiva gastaria un nivel de C POR CADA
 * ELEMENTO de la primera lista:
 *
 *     return Cons(GetCar(a), AppendLists(GetCdr(a), b));
 *
 * y la pila de C es de solo 4096 bytes, asi que un (APPEND l1 l2) con
 * unas decenas de elementos en l1 colgaria la maquina sin aviso -- y
 * CAS.LSP usa APPEND. La reescritura no es una optimizacion: es lo que
 * hace que la longitud de una lista deje de consumir pila de CPU.
 *
 * Construye hacia adelante enganchando cada par nuevo al cdr del
 * anterior (por eso hizo falta SetCdr, ver heap_ops.h). Una sola
 * pasada, N celdas, cero basura -- construir del reves y luego invertir
 * gastaria 2N y dejaria N muertas.
 *
 * Con un primer argumento que no sea lista ni NIL (un entero, por
 * ejemplo) el bucle avanza solo mientras haya TPAIR, asi que ese caso
 * devuelve `b`; comprobar `GetTag(a) == TNIL` y seguir con GetCar/GetCdr
 * habria recorrido indices de celda basura, porque el builtin APPEND no
 * valida sus argumentos. */
static CellIdx AppendLists(CellIdx a, CellIdx b) {
    CellIdx cabeza, cola, nueva;

    if (GetTag(a) != TPAIR) {
        return b;
    }

    cabeza = Cons(GetCar(a), NIL_CELL);
    if (HeapError) return NIL_CELL;
    cola = cabeza;
    a = GetCdr(a);

    while (GetTag(a) == TPAIR) {
        nueva = Cons(GetCar(a), NIL_CELL);
        if (HeapError) return NIL_CELL;
        SetCdr(cola, nueva);
        cola = nueva;
        a = GetCdr(a);
    }

    SetCdr(cola, b);
    return cabeza;
}

/* -------------------------------------------------------------------------
 * EqualStruct -- ITERATIVA DEL TODO, con pila explicita en la REU
 * ---------------------------------------------------------------------
 * Una version recursiva por CAR y por CDR gastaria un nivel de C por
 * cada elemento Y por cada nivel de anidamiento. Dejar el CAR recursivo
 * "porque el anidamiento en los programas reales no pasa de 9" es un
 * error de razonamiento: esos 9 niveles son el anidamiento del CODIGO
 * FUENTE, y una funcion LISP de tres lineas como ANIDA construye 100
 * niveles en tiempo de ejecucion. Por eso (EQUAL HONDA (ANIDA 100))
 * debe funcionar. El mismo criterio vale para el guard del printer: esta
 * para lo que el EVALUADOR pueda construir en tiempo de ejecucion, que
 * no tiene por que parecerse a lo que se escribio.
 *
 * No recursa por ningun lado: apila el par (car_a, car_b) y sigue el
 * bucle por (cdr_a, cdr_b). Misma tecnica que MarkCell, misma cota
 * demostrable (a lo sumo un empuje por par visitado, luego nunca mas de
 * MAXCELL), y la pila vive en la REU, donde el espacio no es problema.
 * ------------------------------------------------------------------- */

typedef struct {
    CellIdx a;
    CellIdx b;
} ParComparar;

/* La pila de comparacion vive en la REU (reu.h). Cada par va o viene con
 * una transferencia de 4 bytes. 68 accesos en toda la bateria REGRESS +
 * CAS + PCAS (medido con el banco de pruebas en PC): no es ruta
 * caliente. */
#define REU_DIR_EQ(i) (REU_EQSTACK + ((unsigned long)(i) << REU_DESPL_EQ))
#define EQSTACK_MAX MAXCELL

static int EqualStruct(CellIdx a, CellIdx b) {
    static ParComparar par;   /* bufer de la transferencia con la REU */
    unsigned long tope = 0;
    unsigned char tagA, tagB;
    int iguales;

    for (;;) {
        tagA = GetTag(a);
        tagB = GetTag(b);

        if (tagA != tagB) {
            iguales = 0;
        } else if (tagA == TPAIR) {
            /* Apilar los CAR para despues, seguir por los CDR sin
             * apilar ni recursar. */
            if (tope >= EQSTACK_MAX) {
                /* Imposible por la cota, pero un desbordamiento aqui
                 * corromperia la region contigua de la REU en silencio. */
                EvalError = 1;
                return 0;
            }
            par.a = GetCar(a);
            par.b = GetCar(b);
            reu_stash(&par, REU_DIR_EQ(tope), sizeof(ParComparar));
            tope++;
            a = GetCdr(a);
            b = GetCdr(b);
            continue;
        } else {
            switch (tagA) {
                case TNIL:
                    iguales = 1;
                    break;
                case TSYM:
                    iguales = (GetSymIdx(a) == GetSymIdx(b));
                    break;
                case TSTRING: {
                    char textoA[MAXSTRLEN + 1];
                    char textoB[MAXSTRLEN + 1];
                    StrtabGet(GetStrIdx(a), textoA);
                    StrtabGet(GetStrIdx(b), textoB);
                    iguales = (strcmp(textoA, textoB) == 0);
                    break;
                }
                case TINT:
                    iguales = (GetIntValue(a) == GetIntValue(b));
                    break;
                case TFLOAT:
                    iguales = (GetFloatValue(a) == GetFloatValue(b));
                    break;
                case TRAT: {
                    CellIdx innerA = GetCar(a);
                    CellIdx innerB = GetCar(b);
                    iguales = (GetIntValue(GetCar(innerA)) == GetIntValue(GetCar(innerB)) &&
                               GetIntValue(GetCdr(innerA)) == GetIntValue(GetCdr(innerB)));
                    break;
                }
                default:
                    iguales = 0;
                    break;
            }
        }

        if (!iguales) return 0;
        if (tope == 0) return 1;

        tope--;
        reu_fetch(&par, REU_DIR_EQ(tope), sizeof(ParComparar));
        a = par.a;
        b = par.b;
    }
}
