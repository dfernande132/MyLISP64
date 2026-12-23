#include "gc.h"
#include "reu.h"
#include "pila_tareas.h"

/* =========================================================================
 * Ver gc.h.
 * ========================================================================= */

/* ---- Pila de marcado, en la REU. Direccion: reu.h ----
 * Cada entrada (un CellIdx, 2 bytes) va o viene con una transferencia
 * DMA. En una medicion con un banco de pruebas en PC (la REU simulada
 * con un array) fueron 12 758 accesos en REGRESS + CAS + PCAS, muy
 * lejos de las rutas calientes, asi que no se optimiza. */
#define REU_DIR_GC(i) (REU_GCSTACK + ((unsigned long)(i) << REU_DESPL_GC))

/* Mapa de remapeo de CompactarStrtab(). Array estatico en RAM
 * (255 bytes): hay sitio y asi no cuesta ni una transferencia a la REU. */
#ifdef BUFFERS_ALTOS
#include "ram_alta.h"
#define strMap ((unsigned char *) STRMAP_RAM_BASE)   /* RAM alta, ver ram_alta.h */
#else
static unsigned char strMap[MAXSTR];
#endif

/* COTA DEMOSTRABLE, no una estimacion: cada celda se marca en el
 * MOMENTO DE APILARLA, y solo se apila si no estaba marcada, asi que
 * ninguna celda entra dos veces. Con eso, la pila no puede superar
 * MAXCELL entradas ni en el peor caso imaginable. 32 768 entradas x 2
 * bytes = 64 KB de REU (de 512 KB como minimo). */
#define GCSTACK_MAX MAXCELL

static unsigned long gc_tope = 0;

unsigned int GCProfundidadMaxima = 0;

/* -------------------------------------------------------------------------
 * MarkCell ITERATIVA
 * ---------------------------------------------------------------------
 * Una MarkCell recursiva sobre la estructura de los datos vivos (un
 * TPAIR recursa en car Y en cdr, o sea un nivel de C por cada ELEMENTO
 * de una lista) se cuelga con facilidad en el 6502: la pila de C es de
 * 4096 bytes y el disparador NO depende de cuanta recursion LISP hubo,
 * sino de la FORMA DE LOS DATOS VIVOS en el instante del GC. Una lista
 * larga basta, y es lo que produce cualquier programa del CAS. Por eso
 * el marcado es iterativo, con una pila explicita en la REU.
 *
 * Esa pila cuesta 64 KB de la REU, o sea nada, asi que se elige la
 * version SIMPLE (apilar todo hijo no marcado): es mucho mas facil de
 * verificar y no hay motivo para pagar complejidad por espacio.
 * ------------------------------------------------------------------- */

static void empujar(CellIdx c) {
    if (c >= HeapNextFree()) return;   /* fuera del heap entregado */
    if (GetMark(c)) return;            /* ya vista */

    /* Marcar AL APILAR, no al desapilar: es lo que garantiza que ninguna
     * celda entre dos veces, y con ello la cota de GCSTACK_MAX. */
    SetMark(c, 1);

    if (gc_tope >= GCSTACK_MAX) {
        /* Imposible por la cota de arriba. Se comprueba igualmente: un
         * desbordamiento silencioso aqui corromperia la region contigua de la REU, y
         * el coste de la comprobacion es una comparacion. */
        HeapError = 1;
        ErrorFlag = 1;
        return;
    }
    reu_stash(&c, REU_DIR_GC(gc_tope), sizeof(CellIdx));
    gc_tope++;
    if (gc_tope > (unsigned long)GCProfundidadMaxima) {
        GCProfundidadMaxima = (unsigned int)gc_tope;
    }
}

static void MarkCell(CellIdx raiz) {
    CellIdx idx, inner;

    empujar(raiz);

    while (gc_tope > 0) {
        gc_tope--;
        reu_fetch(&idx, REU_DIR_GC(gc_tope), sizeof(CellIdx));

        switch (GetTag(idx)) {
            case TPAIR:
                empujar(GetCar(idx));
                empujar(GetCdr(idx));
                break;

            case TRAT:
                /* La celda TRAT guarda UN CellIdx a un TPAIR con
                 * numerador y denominador (heap_ops.h). Apilar el par
                 * interno basta -- sus dos componentes los apilara el
                 * caso TPAIR cuando le toque. Se apilan tambien de forma
                 * explicita: son llamadas idempotentes. */
                inner = GetCar(idx);
                empujar(inner);
                if (inner < HeapNextFree()) {
                    empujar(GetCar(inner));
                    empujar(GetCdr(inner));
                }
                break;

            case TCLOSURE:
                empujar(GetClosureParams(idx));
                empujar(GetClosureBody(idx));
                empujar(GetClosureEnv(idx));
                break;

            default:
                /* TSYM, TINT, TFLOAT, TNIL, TSTRING, TFREE: sin punteros
                 * que seguir, ya marcada al apilarla */
                break;
        }
    }
}

/* -------------------------------------------------------------------------
 * FASE 4: compactar strtab.
 *
 * Recorrer, remapear, reescribir el indice.
 * ------------------------------------------------------------------- */
static void CompactarStrtab(void) {
    static char buffer[MAXSTRLEN + 1];
    CellIdx tope = HeapNextFree();
    CellIdx i;
    unsigned int stridx, contador;

    for (i = 0; i < MAXSTR; i++) strMap[i] = 0xFF;   /* 0xFF = ninguna celda viva la usa */

    /* F7 (1.5.1): los textos se mueven en orden de INDICE, no de celda.
     * Tras un GC las celdas se reutilizan de mayor a menor, y compactar en
     * orden de celda podia escribir sobre un texto vivo que aun no se
     * habia movido. Tres pasadas, sin memoria extra:
     *   1) marcar en strMap los indices de texto que usa alguna celda viva;
     *   2) mover los textos vivos en orden de indice ascendente (el destino
     *      es siempre <= al origen, no pisa nada) y anotar el indice nuevo;
     *   3) reescribir el indice en las celdas. */
    for (i = 0; i < tope; i++) {
        if (GetMark(i) && GetTag(i) == TSTRING) strMap[GetStrIdx(i)] = 0;
    }

    contador = 0;
    for (stridx = 0; stridx < nstrs; stridx++) {
        if (strMap[stridx] != 0xFF) {
            StrtabGet(stridx, buffer);
            StrtabPut(contador, buffer);
            strMap[stridx] = (unsigned char)contador;
            contador++;
        }
    }
    nstrs = contador;

    for (i = 0; i < tope; i++) {
        if (GetMark(i) && GetTag(i) == TSTRING) {
            /* SetCar escribe el campo donde vive el StrIdx (los mismos
             * dos bytes: los accesores son tag-agnosticos, heap_ops.h) */
            SetCar(i, (CellIdx)strMap[GetStrIdx(i)]);
        }
    }
}

/* Contadores del GC. Existen porque el
 * recolector es MUDO: no imprime nada ni cuando salta solo ni cuando lo
 * pide (CLEAN). Sin estos dos numeros no habria forma de saber si esta
 * corriendo, y hace falta -- se acaban de arreglar LiveUsagePercent() y
 * el umbral de cadenas, que estaban dando cifras falsas (7.13), asi que
 * conviene poder comprobar que ahora se dispara cuando toca en vez de
 * suponerlo. Los muestra (STATUS). */
unsigned int GCVeces = 0;
long GCUltimaRecuperadas = 0;

#ifdef PERFIL
extern unsigned long perfil_jiffies(void);
unsigned long perfil_gc = 0, perfil_gc_n = 0;
static void CollectGarbage_real(CellIdx raizExtra1, CellIdx raizExtra2);
void CollectGarbage(CellIdx raizExtra1, CellIdx raizExtra2) {
    unsigned long t0 = perfil_jiffies();
    CollectGarbage_real(raizExtra1, raizExtra2);
    perfil_gc += perfil_jiffies() - t0;
    perfil_gc_n++;
}
static void CollectGarbage_real(CellIdx raizExtra1, CellIdx raizExtra2) {
#else
void CollectGarbage(CellIdx raizExtra1, CellIdx raizExtra2) {
#endif
    CellIdx tope = HeapNextFree();
    long vivasAntes;
    long vivasDespues;

    /* Una operacion por sentencia: aritmetica de 32 bits, ver 7.13. */
    vivasAntes = (long)HeapNextFree();
    vivasDespues = (long)HeapFreeCount();
    vivasAntes = vivasAntes - vivasDespues;

    /* FASE 1: limpiar marcas y marcar lo alcanzable desde las raices.
     * gc_tope se pone a cero aqui y no dentro de MarkCell: todas las
     * llamadas comparten la misma pila, y cada una la deja vacia al
     * terminar su propio recorrido. */
    HeapClearMarks(tope);
    gc_tope = 0;
    GCProfundidadMaxima = 0;
    MarkCell(NIL_CELL);
    MarkCell(raizExtra1);
    MarkCell(raizExtra2);

    /* ---------------------------------------------------------------
     * CUARTA RAIZ: LA PILA DE TAREAS
     * ---------------------------------------------------------------
     * Las tres raices de arriba (NIL, T y GlobalEnv) bastan MIENTRAS el
     * GC corra entre expresiones. Se dio por hecho que siempre era asi
     * y NO lo es: (CLEAN) lo teclea el usuario donde quiera, y el GC
     * automatico de LOAD corre con las tareas del propio (LOAD "x")
     * puestas.
     *
     * La pila de tareas guarda, ademas de las expresiones pendientes y
     * los argumentos ya evaluados, los ENTORNOS de las llamadas vivas.
     * Un entorno de llamada es un frame nuevo encadenado a GlobalEnv, y
     * la unica referencia a ese frame es esta pila. Sin marcarla, un
     * (CLEAN) en medio de una evaluacion se lo lleva, la cadena hasta
     * GlobalEnv queda rota, y a partir de ahi CUALQUIER simbolo sale
     * como no ligado -- no se pierde una variable local, se pierde el
     * acceso a todo.
     *
     * MEDIDO con el banco de pruebas en PC antes y despues (CLEANSTRESS.LSP): seis
     * escenarios -- argumentos a medio evaluar, frame de LET, clausulas
     * de COND, EVAL anidado, 60 entornos apilados y una clausura
     * construida en ejecucion -- fallan los seis sin esto y pasan los
     * seis con esto.
     *
     * Se marcan las TRES celdas de cada tarea sin mirar el 'kind': cada
     * tipo usa un subconjunto distinto de c1/c2/c3, y una tabla de que
     * campo vale para cada uno seria trece casos que hay que acordarse
     * de tocar al anadir la tarea catorce. Marcar de mas es gratis
     * (MarkCell ignora lo que no es celda viva y no reentra dos veces);
     * marcar de menos es corrupcion silenciosa.
     * --------------------------------------------------------------- */
    {
        unsigned int nTareas = PilaTareasTope();
        unsigned int i;
        unsigned char kind;
        CellIdx t1, t2, t3;

        for (i = 0; i < nTareas; i++) {
            PilaTareasLeerEn(i, &kind, &t1, &t2, &t3);
            MarkCell(t1);
            MarkCell(t2);
            MarkCell(t3);
        }
    }

    /* FASE 2: barrer el heap principal (heap_ops.c) */
    HeapSweep();

    /* FASE 3 (coma flotante): no aplica -- los TFLOAT viven DENTRO de la
     * celda, no en una tabla aparte, asi que no hay nada que compactar. */

    /* FASE 4: compactar strtab */
    CompactarStrtab();

    vivasDespues = (long)HeapNextFree();
    {
        long libres = (long)HeapFreeCount();
        vivasDespues = vivasDespues - libres;
    }
    GCUltimaRecuperadas = vivasAntes - vivasDespues;
    GCVeces++;
}

int DeberiaDispararseGC(int umbralPorcentaje) {
    /* Igual que LiveUsagePercent(): una operacion por sentencia. Con el
     * multiplicador como VARIABLE la multiplicacion de 32 bits iba por la
     * rutina general y, con Calypsi en MEGA65 (no re-medido en C64), 200*80
     * salia 32830 en vez de 16000: el umbral quedaba en 328, por encima de
     * MAXSTR, y esta condicion NO SE DISPARABA NUNCA. De ahi que se
     * calcule paso a paso con 'long'. */
    long umbralStrings = (long)MAXSTR;
    long usoCeldas;

    umbralStrings = umbralStrings * (long)umbralPorcentaje;
    umbralStrings = umbralStrings / 100L;

    usoCeldas = LiveUsagePercent();
    if (usoCeldas >= (long)umbralPorcentaje) return 1;
    return ((long)nstrs >= umbralStrings);
}
