#include "pila_tareas.h"
#include "reu.h"

/* =========================================================================
 * Ver pila_tareas.h.
 * ========================================================================= */

/* Direcciones y tamanos: reu.h (un solo sitio los calcula). */

#define MAX_TAREAS MAX_TAREAS_REU   /* 4096: ver reu.h */

/* Una tarea: tipo + hasta tres CellIdx. Ningun sitio depende del tamano
 * exacto salvo la ranura de la REU (8 bytes, ver mas abajo). */
typedef struct {
    unsigned char kind;
    unsigned char relleno;   /* NO se usa: lleva sizeof(Tarea) de 7 a 8.
                              * 7 esta MEDIDO como tamano de ranura ROTO en
                              * cc6502 en el MEGA65 (ver la nota sobre
                              * ranuras en heap_ops.h): una de cada ocho
                              * ranuras de la pila aterrizaba fuera de su
                              * zona, encima de la pila del GC. No daba la
                              * cara porque apilar y desapilar calculan la
                              * MISMA direccion equivocada. */
    CellIdx c1;
    CellIdx c2;
    CellIdx c3;
} Tarea;

/* =========================================================================
 * LA PILA VIVE EN LA REU Y LA CIMA EN RAM.
 * =========================================================================
 * La pila esta en la REU (reu.h) y una tarea va o viene entera, en una
 * transferencia de 8 bytes.
 *
 * El evaluador solo toca la CIMA (es la disciplina que pide
 * pila_tareas.h), asi que la tarea de la cima se tiene en RAM:
 *
 *   cima          copia de la tarea de indice tope-1
 *   cima_valida   1 si 'cima' corresponde de verdad a tope-1
 *   cima_sucia    1 si 'cima' tiene cambios que la REU aun no tiene
 *
 *   Empujar     si la cima actual esta sucia, se guarda en la REU (deja de
 *               ser la cima); la tarea nueva pasa a ser 'cima', sucia.
 *   MutarCima   solo RAM.
 *   Desapilar   tope--, y 'cima' deja de valer. La tarea que se tira NO se
 *               guarda: nadie la va a leer. La que queda arriba esta en la
 *               REU, porque se guardo al empujarle otra encima.
 *   LeerCima    si 'cima' no vale, se trae de la REU.
 *
 * Medido con un banco de pruebas en PC (REGRESS + CAS + PCAS): 274 154
 * operaciones de pila; las rachas sobre una misma tarea son 96 234. La diferencia son
 * transferencias que esta copia en RAM evita.
 *
 * sizeof(Tarea) tiene que ser 8 en el C64: lo es por el byte de relleno
 * de abajo, y 8 es la ranura que supone reu.h (REU_DESPL_TAREA).
 * ========================================================================= */
#define REU_DIR_TAREA(i) (REU_PILA + ((unsigned long)(i) << REU_DESPL_TAREA))

static unsigned int tope = 0;   /* indice de la PRIMERA tarea libre */

static Tarea cima;
static unsigned char cima_valida = 0;
static unsigned char cima_sucia = 0;

unsigned int PilaTareasProfundidadMaxima = 0;

void PilaTareasInit(void) {
    tope = 0;
    cima_valida = 0;
    cima_sucia = 0;
    PilaTareasProfundidadMaxima = 0;
}

unsigned int PilaTareasTope(void) {
    return tope;
}

void PilaTareasEmpujar(unsigned char kind, CellIdx c1, CellIdx c2, CellIdx c3) {
    if (tope >= MAX_TAREAS) {
        HeapError = 1;   /* reutilizamos la misma senal de agotamiento */
        ErrorFlag = 1;
        return;
    }
    if (cima_valida && cima_sucia) {
        /* la que hasta ahora era la cima (tope-1) queda debajo */
        reu_stash(&cima, REU_DIR_TAREA(tope - 1), sizeof(Tarea));
    }
    cima.kind = kind;
    cima.relleno = 0;
    cima.c1 = c1;
    cima.c2 = c2;
    cima.c3 = c3;
    cima_valida = 1;
    cima_sucia = 1;
    tope++;
    if (tope > PilaTareasProfundidadMaxima) PilaTareasProfundidadMaxima = tope;
}

void PilaTareasMutarCima(unsigned char kind, CellIdx c1, CellIdx c2, CellIdx c3) {
    cima.kind = kind;
    cima.relleno = 0;
    cima.c1 = c1;
    cima.c2 = c2;
    cima.c3 = c3;
    cima_valida = 1;
    cima_sucia = 1;
}

void PilaTareasDesapilar(void) {
    if (tope > 0) {
        tope--;
        cima_valida = 0;
        cima_sucia = 0;
    }
}

/* Lee los cuatro campos de la cima con UN solo acceso. */
void PilaTareasLeerCima(unsigned char *kind, CellIdx *c1, CellIdx *c2, CellIdx *c3) {
    if (!cima_valida) {
        reu_fetch(&cima, REU_DIR_TAREA(tope - 1), sizeof(Tarea));
        cima_valida = 1;
        cima_sucia = 0;
    }
    *kind = cima.kind;
    *c1 = cima.c1;
    *c2 = cima.c2;
    *c3 = cima.c3;
}

/* Acceso por indice, solo para que el GC pueda recorrer la pila entera y
 * marcar sus celdas. Ver pila_tareas.h. La cima puede estar solo en RAM:
 * si piden esa, sale de 'cima'. */
void PilaTareasLeerEn(unsigned int i, unsigned char *kind,
                      CellIdx *c1, CellIdx *c2, CellIdx *c3) {
    static Tarea t;

    if (cima_valida && i == tope - 1) {
        *kind = cima.kind;
        *c1 = cima.c1;
        *c2 = cima.c2;
        *c3 = cima.c3;
        return;
    }
    reu_fetch(&t, REU_DIR_TAREA(i), sizeof(Tarea));
    *kind = t.kind;
    *c1 = t.c1;
    *c2 = t.c2;
    *c3 = t.c3;
}
