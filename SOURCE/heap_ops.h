#ifndef HEAP_OPS_H
#define HEAP_OPS_H

/* =========================================================================
 * MyLISP64 - Heap de celdas en la REU
 * =========================================================================
 * La API publica es la misma, nombre por nombre, que en las demas
 * versiones de MyLISP (QL, Spectrum Next, MEGA65): eval.c, eval_iterativo.c, gc.c,
 * printer.c y parser.c llaman a estas funciones y no saben donde viven las
 * celdas.
 *
 * Cada celda ocupa 8 bytes: etiqueta, marca y seis de carga util. El heap
 * esta en la REU; en RAM solo hay una celda de cache (reu.h), de modo que
 * leer o escribir una celda es una transferencia DMA si no es la que ya
 * esta en la cache. El acceso va por celda_r()/celda_w() (heap_ops.c), y
 * ningun otro modulo conoce el formato de la celda.
 *
 * Decisiones del LENGUAJE que se mantienen tal cual en todas las versiones:
 *
 *   - Los tags y sus valores (TPAIR=0 ... TSTRING=8).
 *   - NIL_CELL es la celda 0, una celda REAL creada en heap_ops_init(). El
 *     centinela de la lista de libres es 0xFFFF.
 *   - TRAT guarda UN CellIdx que apunta a un TPAIR con numerador y
 *     denominador: cada racional cuesta cuatro celdas, y el codigo que lee
 *     un racional lo hace con GetCar(idx) -> par interno.
 *   - Los simbolos se internan por NOMBRE (InternSym devuelve un indice de
 *     symtab), no por celda: dos TSYM del mismo nombre pueden ser dos
 *     celdas distintas con el mismo sym_idx, y la igualdad de simbolos
 *     compara sym_idx.
 *   - La tabla de strings NO tiene pila de libres: el GC la compacta
 *     (CompactarStrtab).
 *   - Los accesores son TAG-AGNOSTICOS: GetCar() sobre un TRAT devuelve su
 *     par interno, GetSymIdx() y GetCar() leen los mismos dos bytes. Esto
 *     funciona porque todos los miembros de 16 bits de la union empiezan
 *     en el mismo sitio.
 * ========================================================================= */

/* --- tags de celda (constantes en vez de enum, para controlar el byte
   almacenado con precision) --- */
#define TPAIR    0
#define TSYM     1
#define TINT     2
#define TRAT     3
#define TFLOAT   4
#define TNIL     5
#define TFREE    6
#define TCLOSURE 7
#define TSTRING  8

typedef unsigned int CellIdx;   /* 16 bits sin signo en Calypsi */

/* 32768 celdas x 8 bytes = 262 144 B de la REU. El techo real no es la
 * memoria sino el rango de CellIdx (16 bits SIN signo, con 0xFFFF
 * reservado como centinela de la lista de libres): 32768 queda muy por
 * debajo. Los bucles que recorren celdas (HeapSweep, CompactarStrtab)
 * usan CellIdx y no 'int' con signo, donde 32768 desbordaria en silencio.
 *
 * MAXCELL acota tambien la pila de marcado del GC (x2 B) y la de EQUAL
 * (x4 B) en la REU; reu.h coloca todas las zonas con constantes de
 * compilacion. Los TAMANOS de ranura son potencias de dos (ver mas
 * abajo): subir MAXCELL cambia cuantas ranuras hay, no como de grandes
 * son. */
#define MAXCELL   32768

/* -------------------------------------------------------------------------
 * LIMITES DE LAS TABLAS
 * -------------------------------------------------------------------------
 * MAXSYM 512 simbolos de SYMLEN 15 caracteres significativos, MAXSTR 255
 * textos de MAXSTRLEN 63.
 *
 * MAXSYM se agota de forma ACUMULATIVA en toda la sesion, no por fichero:
 * el GC compacta la tabla de textos (CompactarStrtab) pero NO toca
 * 'nsyms'. Es correcto -- un simbolo internado puede estar referenciado
 * desde cualquier sitio -- pero significa que cargar varios ficheros
 * seguidos suma sus simbolos. REGRESS.LSP + CAS.LSP + PCAS.LSP dejan
 * 241 simbolos internados en el C64.
 *
 * El coste de subir MAXSYM no es memoria sino TIEMPO: InternSym() hace
 * busqueda LINEAL sobre 'nsyms' (los que hay de verdad, no MAXSYM) y se
 * llama por cada simbolo de cada linea leida. Subir el techo no alarga
 * ninguna busqueda; solo permite que nsyms crezca mas antes de agotarse.
 *
 * Los cuatro se definen SOLO AQUI (lexer.h incluye esta cabecera): si el
 * lexer y el heap tuvieran cada uno su limite, uno truncaria en silencio
 * lo que el otro admite.
 * ------------------------------------------------------------------- */
#define MAXSYM 512

/* -------------------------------------------------------------------------
 * TODAS LAS RANURAS SON POTENCIA DE DOS. NO ES ESTETICA.
 * -------------------------------------------------------------------------
 * Medido en MEGA65 (emulador Xemu), con cc6502 (no re-medido en C64): con ciertos tamanos de
 * ranura, la direccion de un elemento de una tabla sale con LOS DOS BYTES
 * BAJOS INTERCAMBIADOS. La CAUSA no se ha establecido; lo que manda es la
 * tabla, que esta medida y no depende de por que:
 *
 *     BIEN:  1, 2, 4, 8, 16, 17, 32, 64
 *     MAL:   7, 37, 61
 *
 * Los que van bien son los que el compilador resuelve con desplazamientos
 * en linea (las potencias de dos, y el 17 = 16+1). Los que van mal son los
 * que le obligan a llamar a la rutina general de multiplicacion. Con una
 * ranura de 61 el indice 5 daba 12545 en vez de 305 (0x0131 -> 0x3101),
 * y la escritura caia en otra ranura de simbolos. Esa medida no se ha
 * repetido en el C64, pero se conserva la regla: se comprueba de un
 * vistazo y sobrevive a cambios futuros.
 *
 * Las ranuras de MyLISP64 son 8 (celda), 64 (texto), 16 (simbolo), 8
 * (tarea), 2 (pila del GC) y 4 (pila de EQUAL); reu.h las coloca.
 * ------------------------------------------------------------------- */
#define SYMLEN 15

/* 255 es EL TECHO, no un numero elegido: CompactarStrtab (gc.c) guarda el
 * indice remapeado en un 'unsigned char nuevo' y usa 0xFF = 255 como
 * centinela de "aun sin remapear". Con MAXSTR 255 los indices validos son
 * 0..254 y el centinela queda libre; con 256 el indice 255 seria
 * indistinguible del centinela y el GC perderia cadenas EN SILENCIO.
 * Subir de aqui exige cambiar ese tipo a 'unsigned int' y doblar la zona
 * STRMAP. */
#define MAXSTR 255
/* 63+1 = 64 y 15+1 = 16: ranuras potencia de dos, ver arriba. */
#define MAXSTRLEN 63

/* La tabla de textos vive en la REU; la de simbolos, en la RAM del C64
 * ($A000-$BFFF, bajo la ROM de BASIC; ver reu.h). Se accede por indice,
 * nunca por puntero directo. */
void SymtabGet(unsigned int i, char destino[SYMLEN + 1]);
void StrtabGet(unsigned int i, char destino[MAXSTRLEN + 1]);
void StrtabPut(unsigned int i, const char origen[MAXSTRLEN + 1]);

extern unsigned int nsyms;
extern unsigned int nstrs;

extern CellIdx NIL_CELL;
extern int ErrorFlag;
extern int HeapError;

void heap_ops_init(void);

/* --- gestion basica --- */
CellIdx NewCell(void);

/* --- constructores --- */
CellIdx Cons(CellIdx a, CellIdx b);
CellIdx MakeInt(long v);
CellIdx MakeFloat(float v);
CellIdx MakeRat(long n, long d);
CellIdx MakeString(const char *s);
CellIdx MakeSym(unsigned int symidx);
CellIdx MakeClosure(CellIdx parametros, CellIdx cuerpo, CellIdx entorno);

/* --- tabla de simbolos --- */
unsigned int InternSym(const char *name);

/* --- accesores de lectura --- */
unsigned char GetTag(CellIdx idx);
CellIdx       GetCar(CellIdx idx);
CellIdx       GetCdr(CellIdx idx);
long          GetIntValue(CellIdx idx);
float         GetFloatValue(CellIdx idx);
unsigned int  GetSymIdx(CellIdx idx);
unsigned int  GetStrIdx(CellIdx idx);
CellIdx       GetClosureParams(CellIdx idx);
CellIdx       GetClosureBody(CellIdx idx);
CellIdx       GetClosureEnv(CellIdx idx);

/* Mutacion de bajo nivel -- solo para uso interno del entorno global
 * (p. ej. SetCar(GlobalEnv, ...) al hacer DEFINE). NUNCA se expone al
 * lenguaje Lisp; MyLISP sigue siendo deliberadamente inmutable. */
void SetCar(CellIdx idx, CellIdx nuevoCar);

/* SetCdr: no existia en el original. Se anade con la MISMA restriccion
 * que SetCar -- uso interno, nunca expuesta al lenguaje: MyLISP sigue
 * sin RPLACD ni forma alguna de mutar una lista ya construida.
 *
 * Hace falta para construir listas de forma ITERATIVA: para anadir por
 * el final hay que poder tocar el cdr del ultimo par. La alternativa
 * (construir del reves y luego invertir) gasta el doble de celdas y
 * deja la mitad como basura. La usa AppendLists(); ver eval.c. */
void SetCdr(CellIdx idx, CellIdx nuevoCdr);

/* --- soporte del GC mark-sweep ---
 * El byte de marca vive DENTRO de la celda, no en un array aparte. */
unsigned char GetMark(CellIdx idx);
void SetMark(CellIdx idx, unsigned char valor);

CellIdx HeapNextFree(void);
void HeapSweep(void);
void HeapClearMarks(CellIdx tope);

/* Contador de celdas libres en TIEMPO REAL (O(1) para leerlo): recorrer
 * la lista de libres en cada consulta seria inaceptable, porque
 * DeberiaDispararseGC() se llama a menudo. */
long HeapFreeCount(void);

/* --- v1.5: SAVE / RESTORE (ver io.c y heap_ops.c) --- */
void HeapSnapCells(CellIdx base, unsigned int n, unsigned char *buf);
void HeapSnapSyms(unsigned int base, unsigned int n, unsigned char *buf);
void HeapSnapStrs(unsigned int base, unsigned int n, unsigned char *buf);
void HeapRestoreBegin(CellIdx ncells, unsigned int nsy, unsigned int nst);
int  HeapRestoreCells(CellIdx base, unsigned int n, unsigned char *buf,
                      CellIdx ncells, unsigned int nsy, unsigned int nst);
void HeapRestoreSyms(unsigned int base, unsigned int n, unsigned char *buf);
void HeapRestoreStrs(unsigned int base, unsigned int n, unsigned char *buf);

/* Porcentaje de celdas VIVAS (entregadas menos las que estan en la lista
 * de libres). Es aritmetica pura sobre dos contadores del heap -- ni marca
 * ni barre --, asi que vive aqui y no en gc.c. */
long LiveUsagePercent(void);

#endif
