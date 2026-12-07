#include <string.h>
#include "heap_ops.h"
#include "reu.h"

/* =========================================================================
 * Heap de celdas, tabla de simbolos y tabla de textos. Ver heap_ops.h para
 * el modelo de datos.
 *
 * Las celdas y los textos viven en la REU; la tabla de simbolos, en la RAM
 * del C64 bajo la ROM de BASIC. Las direcciones de la REU vienen de reu.h,
 * que coloca todas las zonas con sus tamanos.
 * ========================================================================= */

/* ---- Formato de celda: 8 bytes, tag + mark + payload compartido ----
 *
 * Todos los modulos pasan por los accesores, asi que ninguno depende de la
 * posicion de un byte concreto de la celda.
 *
 * Que todos los miembros de 16 bits de la union empiecen en el mismo
 * offset es lo que hace que los accesores sean tag-agnosticos:
 *   - GetCar()/GetSymIdx()/GetStrIdx() leen el mismo sitio.
 *   - TRAT usa par.car para apuntar a su par interno.
 *   - TFREE usa par.cdr como enlace de la lista de libres.
 *
 * Calypsi no alinea ni mete padding por defecto, asi que esto son 8 bytes
 * exactos. El resto del programa lo da por hecho (reu.h: una ranura de 8
 * bytes por celda); no hay comprobacion en tiempo de ejecucion, y el
 * indicio de que es cierto es que REGRESS.LSP pasa en la maquina. */
typedef struct {
    unsigned char tag;
    unsigned char mark;
    union {
        long  int_val;      /* TINT */
        float float_val;    /* TFLOAT (IEEE-754 de 32 bits) */
        struct {
            CellIdx car;
            CellIdx cdr;
        } par;              /* TPAIR; TRAT usa solo car; TFREE usa cdr */
        struct {
            CellIdx params;
            CellIdx cuerpo;
            CellIdx entorno;
        } closure;          /* TCLOSURE -- tres CellIdx, 6 bytes justos */
        CellIdx sym_idx;    /* TSYM */
        CellIdx str_idx;    /* TSTRING */
        unsigned char raw[6];
    } payload;
} Cell;

/* =========================================================================
 * CACHE DE UNA CELDA
 * =========================================================================
 * El heap vive en la REU (reu.h): la CPU no puede tocar una celda en su
 * sitio, y cada acceso es una transferencia DMA de la celda entera a
 * reu_celda, un bufer fijo de 8 bytes en RAM. El bufer recuerda de que
 * celda es:
 *
 *   cache_idx    que celda hay ahora mismo en reu_celda (0xFFFF = ninguna)
 *   cache_sucia  1 si se ha escrito en el bufer y aun no se ha devuelto
 *
 *   leer celda i:     si i != cache_idx -> cambiar(i).  Usar el bufer.
 *   escribir celda i: lo mismo, y cache_sucia = 1.
 *   cambiar(i):       si esta sucia, stash de la vieja; fetch de la nueva.
 *
 * POR QUE UNA Y NO MAS. Medido con un banco de pruebas en PC que cuenta
 * los accesos (REGRESS + CAS + PCAS): 3 456 911 accesos a campo
 * quedan en 2 088 258 fetch + 173 648 stash con una celda (-35 %); con 128
 * celdas en correspondencia directa serian 1 235 438 fetch. Recorrer listas
 * tiene poca localidad: mas cache casi no compra nada.
 *
 * 0xFFFF sirve de "ninguna" porque nunca es un indice valido: el mayor es
 * MAXCELL-1 = 32767, y es el mismo valor que FREELIST_NONE.
 *
 * REGLA PARA QUIEN TOQUE ESTE FICHERO: el puntero que devuelven celda_r()
 * y celda_w() apunta al UNICO bufer. Deja de valer en cuanto se pide otra
 * celda. Nunca guardar dos a la vez:
 *
 *     MAL:   a = celda_r(i); b = celda_r(j); x = a->tag + b->tag;
 *     BIEN:  t = celda_r(i)->tag;  x = t + celda_r(j)->tag;
 *
 * Y todo lo que lea o escriba celdas en la REU SIN pasar por aqui (el
 * barrido por bloques de mas abajo) tiene que llamar antes a
 * cache_vaciar().
 * ========================================================================= */
#define CACHE_NINGUNA ((CellIdx)0xFFFFU)
#define CACHE ((Cell *)reu_celda)

#ifdef PERFIL
unsigned long perfil_fetch = 0, perfil_stash = 0;
unsigned long perfil_reu = 0;   /* jiffies dentro de fetch/stash de celda */
extern unsigned long perfil_jiffies(void);
static unsigned long perfil_t0;
#define PERFIL_REU_INI (perfil_t0 = perfil_jiffies())
#define PERFIL_REU_FIN (perfil_reu += perfil_jiffies() - perfil_t0)
#define PERFIL_F perfil_fetch++
#define PERFIL_S perfil_stash++
#else
#define PERFIL_REU_INI
#define PERFIL_REU_FIN
#define PERFIL_F
#define PERFIL_S
#endif

static CellIdx cache_idx = CACHE_NINGUNA;
static unsigned char cache_sucia = 0;

static void cache_cambiar(CellIdx idx) {
    if (cache_sucia) {
        PERFIL_REU_INI;
        reu_celda_stash(cache_idx);
        PERFIL_REU_FIN;
        PERFIL_S;
        cache_sucia = 0;
    }
    PERFIL_REU_INI;
    reu_celda_fetch(idx);
    PERFIL_REU_FIN;
    PERFIL_F;
    cache_idx = idx;
}

/* Devuelve la celda sucia a la REU y olvida cual habia. */
static void cache_vaciar(void) {
    if (cache_sucia) {
        PERFIL_REU_INI;
        reu_celda_stash(cache_idx);
        PERFIL_REU_FIN;
        PERFIL_S;
        cache_sucia = 0;
    }
    cache_idx = CACHE_NINGUNA;
}

static Cell *celda_r(CellIdx idx) {
    if (idx != cache_idx) cache_cambiar(idx);
    return CACHE;
}

static Cell *celda_w(CellIdx idx) {
    if (idx != cache_idx) cache_cambiar(idx);
    cache_sucia = 1;
    return CACHE;
}

/* ---- Tabla de strings ----
 * Sin lista de huecos libres: los huecos de strtab no se reciclan uno a
 * uno, los compacta el GC (CompactarStrtab). */
typedef struct {
    char texto[MAXSTRLEN + 1];
} StrSlot;

/* La ranura entera (64 B) va y viene de la REU con una sola transferencia:
 * ver StrtabGet()/StrtabPut(). */
#define REU_DIR_STR(i) (REU_STRTAB + ((unsigned long)(i) << REU_DESPL_STR))

/* ---- Tabla de simbolos ----
 * Solo el nombre: el interning es por nombre -> indice, y la celda la crea
 * MakeSym() aparte (ver heap_ops.h). */
typedef struct {
    char nombre[SYMLEN + 1];
} SymSlot;

/* La tabla de simbolos esta en la RAM del C64, no en la REU. Son
 * 512 x 16 = 8192 B, exactamente la zona $A000-$BFFF que queda libre al
 * desconectar la ROM de BASIC. Motivo, medido con el banco de pruebas en
 * PC: al cargar CAS.LSP, InternSym visita 63 981 ranuras -- el 90 % de
 * todas las transferencias de esa carga si la tabla estuviera en la REU.
 * Si algun dia hace falta esa memoria, la tabla puede volver a la REU.
 *
 * SYMTAB_PTR es un puntero normal. */
#define SYMTAB_PTR ((SymSlot *) SYMTAB_RAM_BASE)

/* Centinela de "no hay siguiente" en la lista de libres. NO puede ser 0:
 * la celda 0 es NIL_CELL, una celda real. */
#define FREELIST_NONE ((CellIdx)0xFFFFU)

unsigned int nsyms = 0;
unsigned int nstrs = 0;

CellIdx NIL_CELL;
int ErrorFlag = 0;
int HeapError = 0;

static CellIdx freelist = FREELIST_NONE;
static CellIdx nextfree = 0;
static long celdasLibres = 0;   /* contador O(1) de celdas en freelist */

/* ---- tablas de simbolos y de textos ---- */

void SymtabGet(unsigned int i, char destino[SYMLEN + 1]) {
    unsigned int j = 0;
    while (j < SYMLEN && SYMTAB_PTR[i].nombre[j] != '\0') {
        destino[j] = SYMTAB_PTR[i].nombre[j];
        j++;
    }
    destino[j] = '\0';
}

/* Una transferencia de la ranura entera, en vez de un bucle byte a byte
 * (que serian hasta 64 transferencias). 'destino' y 'origen'
 * son SIEMPRE buferes de MAXSTRLEN+1 = 64 bytes, el tamano de la ranura:
 * lo dice el prototipo y lo cumplen todos los que llaman (comprobado:
 * eval.c, eval_iterativo.c, printer.c, gc.c y MakeString). Lo que haya
 * detras del terminador viaja tambien y no importa. */
void StrtabGet(unsigned int i, char destino[MAXSTRLEN + 1]) {
    reu_fetch(destino, REU_DIR_STR(i), MAXSTRLEN + 1);
    destino[MAXSTRLEN] = '\0';
}

void StrtabPut(unsigned int i, const char origen[MAXSTRLEN + 1]) {
    reu_stash(origen, REU_DIR_STR(i), MAXSTRLEN + 1);
}

void heap_ops_init(void) {
    nsyms = 0;
    nstrs = 0;
    ErrorFlag = 0;
    HeapError = 0;
    freelist = FREELIST_NONE;
    nextfree = 0;
    celdasLibres = 0;

    /* (NEW) vuelve a pasar por aqui: lo que hubiera en la cache es de la
     * sesion anterior y no hay que devolverlo a la REU. */
    cache_sucia = 0;
    cache_idx = CACHE_NINGUNA;

    /* NIL_CELL es la PRIMERA celda entregada, o sea el indice 0 -- igual
     * que en el original. No es un centinela: es una celda TNIL de
     * verdad, que el evaluador compara por identidad. */
    NIL_CELL = NewCell();
    celda_w(NIL_CELL)->tag = TNIL;
    celda_w(NIL_CELL)->mark = 0;
    celda_w(NIL_CELL)->payload.par.car = 0;
    celda_w(NIL_CELL)->payload.par.cdr = 0;
}

CellIdx NewCell(void) {
    CellIdx idx;

    if (freelist != FREELIST_NONE) {
        idx = freelist;
        freelist = celda_r(idx)->payload.par.cdr;   /* enlace, en la posicion del cdr */
        celdasLibres--;
        return idx;
    }
    if (nextfree >= MAXCELL) {
        HeapError = 1;
        ErrorFlag = 1;
        return NIL_CELL;
    }
    idx = nextfree;
    nextfree++;
    return idx;
}

CellIdx Cons(CellIdx a, CellIdx b) {
    CellIdx idx = NewCell();

    if (HeapError) return NIL_CELL;

    celda_w(idx)->tag = TPAIR;
    celda_w(idx)->mark = 0;
    celda_w(idx)->payload.par.car = a;
    celda_w(idx)->payload.par.cdr = b;
    return idx;
}

CellIdx MakeInt(long v) {
    CellIdx idx = NewCell();

    if (HeapError) return NIL_CELL;

    celda_w(idx)->tag = TINT;
    celda_w(idx)->mark = 0;
    celda_w(idx)->payload.int_val = v;
    return idx;
}

CellIdx MakeFloat(float v) {
    CellIdx idx = NewCell();

    if (HeapError) return NIL_CELL;

    celda_w(idx)->tag = TFLOAT;
    celda_w(idx)->mark = 0;
    celda_w(idx)->payload.float_val = v;
    return idx;
}

/* TRAT indirecto: la celda guarda UN CellIdx que apunta a un TPAIR con
 * numerador y denominador. eval.c, printer.c y gc.c lo leen con
 * GetCar(idx) -> par interno (ver heap_ops.h). */
CellIdx MakeRat(long n, long d) {
    CellIdx numcell, dencell, inner, idx;

    numcell = MakeInt(n);
    if (HeapError) return NIL_CELL;
    dencell = MakeInt(d);
    if (HeapError) return NIL_CELL;
    inner = Cons(numcell, dencell);
    if (HeapError) return NIL_CELL;

    idx = NewCell();
    if (HeapError) return NIL_CELL;

    celda_w(idx)->tag = TRAT;
    celda_w(idx)->mark = 0;
    celda_w(idx)->payload.par.car = inner;
    celda_w(idx)->payload.par.cdr = 0;
    return idx;
}

CellIdx MakeString(const char *s) {
    CellIdx idx;
    static char tmp[MAXSTRLEN + 1];
    unsigned int stridx;

    if (nstrs >= MAXSTR) {
        HeapError = 1;
        ErrorFlag = 1;
        return NIL_CELL;
    }
    stridx = nstrs;
    strncpy(tmp, s, MAXSTRLEN);
    tmp[MAXSTRLEN] = '\0';
    StrtabPut(stridx, tmp);
    nstrs++;

    idx = NewCell();
    if (HeapError) return NIL_CELL;

    celda_w(idx)->tag = TSTRING;
    celda_w(idx)->mark = 0;
    celda_w(idx)->payload.str_idx = (CellIdx)stridx;
    return idx;
}

CellIdx MakeSym(unsigned int symidx) {
    CellIdx idx = NewCell();

    if (HeapError) return NIL_CELL;

    celda_w(idx)->tag = TSYM;
    celda_w(idx)->mark = 0;
    celda_w(idx)->payload.sym_idx = (CellIdx)symidx;
    return idx;
}

CellIdx MakeClosure(CellIdx parametros, CellIdx cuerpo, CellIdx entorno) {
    CellIdx idx = NewCell();

    if (HeapError) return NIL_CELL;

    celda_w(idx)->tag = TCLOSURE;
    celda_w(idx)->mark = 0;
    celda_w(idx)->payload.closure.params = parametros;
    celda_w(idx)->payload.closure.cuerpo = cuerpo;
    celda_w(idx)->payload.closure.entorno = entorno;
    return idx;
}

/* Busqueda LINEAL sobre los 'nsyms' simbolos que hay, una comparacion de
 * memoria normal por simbolo (la tabla esta en RAM). Se llama por cada
 * simbolo de cada linea leida, y es el sitio donde mirar si la lectura de
 * un fichero va lenta. */
unsigned int InternSym(const char *name) {
    unsigned int i, j;
    char truncado[SYMLEN + 1];

    strncpy(truncado, name, SYMLEN);
    truncado[SYMLEN] = '\0';

    for (i = 0; i < nsyms; i++) {
        j = 0;
        while (j <= SYMLEN) {
            char c = SYMTAB_PTR[i].nombre[j];
            if (c != truncado[j]) break;
            if (c == '\0') return i;   /* iguales hasta el final */
            j++;
        }
    }
    if (nsyms >= MAXSYM) {
        HeapError = 1;
        ErrorFlag = 1;
        return 0;   /* mismo espiritu que el "InternSym := 1" del Pascal */
    }
    j = 0;
    while (truncado[j] != '\0') {
        SYMTAB_PTR[nsyms].nombre[j] = truncado[j];
        j++;
    }
    SYMTAB_PTR[nsyms].nombre[j] = '\0';
    i = nsyms;
    nsyms++;
    return i;
}

unsigned char GetTag(CellIdx idx) {
    return celda_r(idx)->tag;
}

CellIdx GetCar(CellIdx idx) {
    return celda_r(idx)->payload.par.car;
}

CellIdx GetCdr(CellIdx idx) {
    return celda_r(idx)->payload.par.cdr;
}

long GetIntValue(CellIdx idx) {
    return celda_r(idx)->payload.int_val;
}

float GetFloatValue(CellIdx idx) {
    return celda_r(idx)->payload.float_val;
}

unsigned int GetSymIdx(CellIdx idx) {
    return celda_r(idx)->payload.sym_idx;
}

unsigned int GetStrIdx(CellIdx idx) {
    return celda_r(idx)->payload.str_idx;
}

CellIdx GetClosureParams(CellIdx idx) {
    return celda_r(idx)->payload.closure.params;
}

CellIdx GetClosureBody(CellIdx idx) {
    return celda_r(idx)->payload.closure.cuerpo;
}

CellIdx GetClosureEnv(CellIdx idx) {
    return celda_r(idx)->payload.closure.entorno;
}

void SetCar(CellIdx idx, CellIdx nuevoCar) {
    celda_w(idx)->payload.par.car = nuevoCar;
}

/* Ver heap_ops.h: uso interno, nunca expuesta al lenguaje. */
void SetCdr(CellIdx idx, CellIdx nuevoCdr) {
    celda_w(idx)->payload.par.cdr = nuevoCdr;
}

unsigned char GetMark(CellIdx idx) {
    return celda_r(idx)->mark;
}

void SetMark(CellIdx idx, unsigned char valor) {
    celda_w(idx)->mark = valor;
}

CellIdx HeapNextFree(void) {
    return nextfree;
}

/* =========================================================================
 * GC POR BLOQUES. Las dos pasadas que recorren el heap entero no usan la
 * cache de una celda: traen 32 celdas de golpe a un bufer, las tratan en
 * RAM y devuelven el bloque.
 *
 * Cuenta, con 32768 celdas: celda a celda serian 32768 fetch + hasta
 * 32768 stash por pasada, a ~150 us cada uno (medido) = hasta 10 s. Por
 * bloques son 1024 + 1024 transferencias de 256 B.
 *
 * BLOQUE_CELDAS es potencia de dos y REU_TAM_CELDA tambien: el tamano del
 * bloque en bytes sale con un desplazamiento.
 * ========================================================================= */
#define BLOQUE_CELDAS 32U
#define BLOQUE_BYTES  (BLOQUE_CELDAS << REU_DESPL_CELDA)
#define EN_BLOQUE(k)  ((Cell *)(bloque + ((unsigned int)(k) << REU_DESPL_CELDA)))
#define REU_DIR_CELDA(i) (REU_HEAP + ((unsigned long)(i) << REU_DESPL_CELDA))

static unsigned char bloque[BLOQUE_BYTES];

/* FASE 1 del GC: poner a 0 la marca de todas las celdas en uso. */
void HeapClearMarks(CellIdx tope) {
    CellIdx base;
    unsigned int n, k;

    cache_vaciar();

    base = 0;
    while (base < tope) {
        n = (unsigned int)(tope - base);
        if (n > BLOQUE_CELDAS) n = BLOQUE_CELDAS;

        reu_fetch(bloque, REU_DIR_CELDA(base), n << REU_DESPL_CELDA);
        for (k = 0; k < n; k++) {
            EN_BLOQUE(k)->mark = 0;
        }
        reu_stash(bloque, REU_DIR_CELDA(base), n << REU_DESPL_CELDA);

        base = (CellIdx)(base + n);
    }
}

/* FASE 2 del GC: barrido. Recorre [0, nextfree) y encadena en la lista
 * de libres toda celda SIN marca, exactamente como la consume NewCell()
 * (enlace en la posicion del cdr). Indices crecientes, asi que la
 * lista de libres queda ordenada. */
void HeapSweep(void) {
    CellIdx base;
    unsigned int n, k;
    unsigned char tocado;

    cache_vaciar();

    freelist = FREELIST_NONE;
    celdasLibres = 0;

    base = 0;
    while (base < nextfree) {
        n = (unsigned int)(nextfree - base);
        if (n > BLOQUE_CELDAS) n = BLOQUE_CELDAS;

        reu_fetch(bloque, REU_DIR_CELDA(base), n << REU_DESPL_CELDA);
        tocado = 0;
        for (k = 0; k < n; k++) {
            if (EN_BLOQUE(k)->mark == 0) {
                EN_BLOQUE(k)->tag = TFREE;
                EN_BLOQUE(k)->payload.par.cdr = freelist;
                freelist = (CellIdx)(base + k);
                celdasLibres++;
                tocado = 1;
            }
        }
        /* Un bloque sin ninguna celda libre no ha cambiado: no se devuelve. */
        if (tocado) {
            reu_stash(bloque, REU_DIR_CELDA(base), n << REU_DESPL_CELDA);
        }

        base = (CellIdx)(base + n);
    }
}

long HeapFreeCount(void) {
    return celdasLibres;
}

/* Ver heap_ops.h: aritmetica sobre los contadores del heap y nada mas. */
long LiveUsagePercent(void) {
    /* Una operacion por sentencia, con locales. La version de una sola
     * expresion pasaba por la rutina general de multiplicacion de 32 bits
     * de cc6502, que en MEGA65 devolvia los bytes bajos intercambiados
     * (ver la nota sobre ranuras en heap_ops.h): el porcentaje que gobierna
     * el GC podia ser falso. */
    long vivas = (long)HeapNextFree();
    long libres = (long)HeapFreeCount();
    long p;

    vivas = vivas - libres;
    p = vivas * 100L;
    p = p / (long)MAXCELL;
    return p;
}
