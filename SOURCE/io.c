#include <string.h>
#include <stdio.h>
#include "io.h"
#include "fileio.h"
#include "heap_ops.h"
#include "reu.h"
#include "eval.h"
#include "gc.h"
#include "parser.h"
#include "colors.h"
#include "messages.h"
#include "errores.h"
#include "petscii_display.h"

/* Buffer de transferencia de 256 bytes: en RAM alta (ram_alta.h) en el
 * interprete; array normal en los bancos de pruebas. */
#ifdef BUFFERS_ALTOS
#include "ram_alta.h"
#define IOBUF ((unsigned char *) IOBUF_RAM_BASE)
#else
static unsigned char iobuf_[256];
#define IOBUF iobuf_
#endif

#define IO_CABECERA   28
#define IO_FORMATO    1
#define IO_NOMBRE_MAX 16
#define IO_CELDAS_BLQ 32U    /* 32 * 8  = 256 B */
#define IO_SIMS_BLQ   16U    /* 16 * 16 = 256 B */
#define IO_TEXTOS_BLQ 4U     /*  4 * 64 = 256 B */

/* Todo el codigo y las constantes de este fichero van a la seccion code_io
 * (memoria programHi, $A000+, ver ram_alta.h). Las variables siguen en
 * zdata. */
#pragma clang section text="code_io" rodata="cdata_io"

extern void EvalReiniciar(void);
extern int  EvalEnlazar(void);

static unsigned int io_suma;

static void suma(const unsigned char *p, unsigned int n) {
    while (n--) {
        io_suma = (unsigned int)(((io_suma << 1) | (io_suma >> 15)) + *p++);
    }
}

static void put16(unsigned char *p, unsigned int v) {
    p[0] = (unsigned char)(v & 0xFF);
    p[1] = (unsigned char)(v >> 8);
}

static unsigned int get16(const unsigned char *p) {
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8);
}

/* ---- nombres ------------------------------------------------------------ */

/* Argumentos de SAVE/RESTORE: exactamente una cadena. La pasa a mayusculas
 * (misma politica que LOAD: el directorio es PETSCII mayuscula). */
static int nombre_de_args(CellIdx args, char *out) {
    unsigned int i;
    unsigned char dot;

    if (GetTag(args) != TPAIR || GetTag(GetCdr(args)) != TNIL ||
        GetTag(GetCar(args)) != TSTRING) {
        return 0;
    }
    StrtabGet(GetStrIdx(GetCar(args)), out);
    dot = 0;
    for (i = 0; out[i] != '\0'; i++) {
        if (out[i] >= 'a' && out[i] <= 'z') out[i] = (char)(out[i] - 32);
        if (out[i] == '.') dot = 1;
    }
    /* Sin extension: .MLS, que es la que lista DIR (igual que en el Next).
     * Si con la extension pasa de 16 caracteres, nombre invalido. */
    if (!dot) {
        if (i + 4 > IO_NOMBRE_MAX) out[0] = '\0';
        else strcpy(out + i, ".MLS");
    }
    return 1;
}

/* Un nombre de disco: 1..16 caracteres y sin los que el DOS interpreta. */
static int nombre_valido(const char *n) {
    unsigned int i;

    if (n[0] == '\0') return 0;
    for (i = 0; n[i] != '\0'; i++) {
        if (i >= IO_NOMBRE_MAX) return 0;
        if (n[i] == ',' || n[i] == ':' || n[i] == '*' || n[i] == '?' ||
            n[i] == '=' || n[i] == '@' || n[i] == '"') return 0;
    }
    return 1;
}

/* Lector anidado (fileio.c): SAVE/DIR/RESTORE no deben cerrar el fichero de
 * un LOAD en curso. */
static int abrir_io(const char *nombre, unsigned char secundaria) {
    fichero_apilar();
    if (!fichero_abrir_sec(nombre, FICHERO_DISPOSITIVO_DISCO, secundaria)) {
        fichero_desapilar();
        return 0;
    }
    return 1;
}

static void anunciar(const char *msg, const char *nombre) {
    INK(COLOR_INSTRUC);
    fputs_ascii(msg, stdout);
    fputs_ascii(nombre, stdout);
    putchar('\n');
    INK(COLOR_ENTRADA);
}

static void hecho(void) {
    INK(COLOR_INSTRUC);
    fputs_ascii(MSG_IO_HECHO, stdout);
    putchar('\n');
    INK(COLOR_ENTRADA);
}

/* ---- directorio --------------------------------------------------------- */

static unsigned int dir_pos, dir_len;

static int dir_byte(void) {
    if (dir_pos >= dir_len) {
        dir_len = fichero_leer_bloque(IOBUF, 128);
        dir_pos = 0;
        if (dir_len == 0) return -1;
    }
    return IOBUF[dir_pos++];
}

static void imprimir_num(unsigned int v) {
    char b[6];
    int i = 5;

    b[5] = '\0';
    do {
        b[--i] = (char)('0' + v % 10);
        v = v / 10;
    } while (v != 0);
    fputs_ascii(b + i, stdout);
}

/* Recorre el directorio. 'mostrar' = pintar los .LSP y .MLS. Devuelve 0 si
 * no se pudo leer el disco; si no, deja en *libres los bloques libres. */
static int dir_recorrer(int mostrar, unsigned int *libres) {
    int a, b, lo, hi, c;
    unsigned int bloques, n, q, i;
    int primera = 1;
    char nombre[IO_NOMBRE_MAX + 1];

    if (!abrir_io("$", 0)) return 0;
    dir_pos = 0;
    dir_len = 0;
    *libres = 0;
    dir_byte();   /* direccion de carga */
    dir_byte();

    if (mostrar) INK(COLOR_INSTRUC);
    for (;;) {
        a = dir_byte();
        b = dir_byte();
        if (a < 0 || b < 0 || (a == 0 && b == 0)) break;
        lo = dir_byte();
        hi = dir_byte();
        if (hi < 0) break;
        bloques = (unsigned int)lo | ((unsigned int)hi << 8);

        n = 0;
        q = 0;
        do {
            c = dir_byte();
            if (c <= 0) break;
            if (c == '"') { q++; continue; }
            if (q == 1 && n < IO_NOMBRE_MAX) nombre[n++] = (char)c;
        } while (1);
        nombre[n] = '\0';

        if (q < 2) {
            *libres = bloques;          /* "NNN BLOCKS FREE." */
        } else if (primera) {
            primera = 0;                /* cabecera con el nombre del disco */
        } else if (mostrar && n >= 4 &&
                   (strcmp(nombre + n - 4, ".LSP") == 0 ||
                    strcmp(nombre + n - 4, ".MLS") == 0)) {
            fputs_ascii(nombre, stdout);
            for (i = n; i < IO_NOMBRE_MAX + 2; i++) putchar(' ');
            imprimir_num(bloques);
            putchar('\n');
        }
        if (c < 0) break;
    }
    fichero_desapilar();
    if (mostrar) {
        imprimir_num(*libres);
        fputs_ascii(MSG_DIR_LIBRES, stdout);
        putchar('\n');
        INK(COLOR_ENTRADA);
    }
    return 1;
}

/* ---- imagen ------------------------------------------------------------- */

static void cabecera(unsigned char *h, CellIdx celdas) {
    memset(h, 0, IO_CABECERA);
    h[0] = 'M'; h[1] = 'Y'; h[2] = 'L'; h[3] = 'S';
    h[4] = IO_FORMATO;
    h[6] = 1; h[7] = 5;
    put16(h + 8,  MAXCELL);
    put16(h + 10, MAXSYM);
    put16(h + 12, SYMLEN);
    put16(h + 14, MAXSTR);
    put16(h + 16, MAXSTRLEN);
    put16(h + 18, celdas);
    put16(h + 20, nsyms);
    put16(h + 22, nstrs);
    put16(h + 24, GlobalEnv);
    put16(h + 26, T_CELL);
}

static int guardar(const char *nombre) {
    char dos[IO_NOMBRE_MAX + 8];
    CellIdx celdas, base;
    unsigned int libres, n, nsy, nst;
    unsigned long tam;

    if (!nombre_valido(nombre)) {
        mostrar_error(MSG_IO_NOMBRE_INVALIDO);
        return 0;
    }
    celdas = HeapNextFree();
    nsy = nsyms;
    nst = nstrs;

    /* Cabe? Se mide antes de tocar el disco. Si el fichero ya existe se
     * cuenta como espacio nuevo: es conservador. */
    tam = 30UL + ((unsigned long)celdas << 3) + ((unsigned long)nsy << 4) +
          ((unsigned long)nst << 6);
    if (!dir_recorrer(0, &libres)) {
        mostrar_error(MSG_IO_DISCO);
        return 0;
    }
    if ((tam + 253UL) / 254UL > (unsigned long)libres) {
        mostrar_error(MSG_SAVE_NO_CABE);
        return 0;
    }

    anunciar(MSG_IO_GUARDANDO, nombre);
    strcpy(dos, "@0:");
    strcat(dos, nombre);
    strcat(dos, ",S,W");
    if (!fichero_escribir_abrir(dos)) {
        mostrar_error(MSG_IO_DISCO);
        return 0;
    }

    io_suma = 0;
    cabecera(IOBUF, celdas);
    suma(IOBUF, IO_CABECERA);
    if (!fichero_escribir(IOBUF, IO_CABECERA)) goto fallo;

    for (base = 0; base < celdas; base = (CellIdx)(base + n)) {
        n = (unsigned int)(celdas - base);
        if (n > IO_CELDAS_BLQ) n = IO_CELDAS_BLQ;
        HeapSnapCells(base, n, IOBUF);
        suma(IOBUF, n << 3);
        if (!fichero_escribir(IOBUF, n << 3)) goto fallo;
    }
    for (base = 0; base < nsy; base = (CellIdx)(base + n)) {
        n = nsy - base;
        if (n > IO_SIMS_BLQ) n = IO_SIMS_BLQ;
        HeapSnapSyms(base, n, IOBUF);
        suma(IOBUF, n << 4);
        if (!fichero_escribir(IOBUF, n << 4)) goto fallo;
    }
    for (base = 0; base < nst; base = (CellIdx)(base + n)) {
        n = nst - base;
        if (n > IO_TEXTOS_BLQ) n = IO_TEXTOS_BLQ;
        HeapSnapStrs(base, n, IOBUF);
        suma(IOBUF, n << 6);
        if (!fichero_escribir(IOBUF, n << 6)) goto fallo;
    }
    put16(IOBUF, io_suma);
    if (!fichero_escribir(IOBUF, 2)) goto fallo;

    if (!fichero_escribir_cerrar()) {
        mostrar_error(MSG_IO_DISCO);
        return 0;
    }
    hecho();
    return 1;

fallo:
    fichero_escribir_cerrar();
    mostrar_error(MSG_IO_DISCO);
    return 0;
}

static int restaurar(const char *nombre) {
    CellIdx celdas, base, genv, tcel;
    unsigned int nsy, nst, n;

    if (!nombre_valido(nombre)) {
        mostrar_error(MSG_IO_NOMBRE_INVALIDO);
        return 0;
    }
    if (!abrir_io(nombre, 2)) {
        mostrar_error_dato(MSG_FICHERO_NO_ENCONTRADO, nombre);
        return 0;
    }
    anunciar(MSG_IO_RECUPERANDO, nombre);

    /* Cabecera. Hasta validarla NO se toca el estado actual. La de
     * referencia (con los valores de ESTA compilacion) va en IOBUF+128. */
    if (fichero_leer_bloque(IOBUF, IO_CABECERA) != IO_CABECERA) goto invalida;
    cabecera(IOBUF + 128, 0);
    if (memcmp(IOBUF, IOBUF + 128, 18) != 0) goto invalida;
    celdas = get16(IOBUF + 18);
    nsy    = get16(IOBUF + 20);
    nst    = get16(IOBUF + 22);
    genv   = get16(IOBUF + 24);
    tcel   = get16(IOBUF + 26);
    if (celdas < 1 || celdas > MAXCELL || nsy > MAXSYM || nst > MAXSTR ||
        genv >= celdas || tcel >= celdas) goto invalida;

    io_suma = 0;
    suma(IOBUF, IO_CABECERA);

    /* A partir de aqui el estado anterior se pierde: cualquier fallo
     * acaba en 'corrupta', que lo deja como tras (NEW). */
    HeapRestoreBegin(celdas, nsy, nst);

    for (base = 0; base < celdas; base = (CellIdx)(base + n)) {
        n = (unsigned int)(celdas - base);
        if (n > IO_CELDAS_BLQ) n = IO_CELDAS_BLQ;
        if (fichero_leer_bloque(IOBUF, n << 3) != (n << 3)) goto corrupta;
        suma(IOBUF, n << 3);
        if (!HeapRestoreCells(base, n, IOBUF, celdas, nsy, nst)) goto corrupta;
    }
    for (base = 0; base < nsy; base = (CellIdx)(base + n)) {
        n = nsy - base;
        if (n > IO_SIMS_BLQ) n = IO_SIMS_BLQ;
        if (fichero_leer_bloque(IOBUF, n << 4) != (n << 4)) goto corrupta;
        suma(IOBUF, n << 4);
        HeapRestoreSyms(base, n, IOBUF);
    }
    for (base = 0; base < nst; base = (CellIdx)(base + n)) {
        n = nst - base;
        if (n > IO_TEXTOS_BLQ) n = IO_TEXTOS_BLQ;
        if (fichero_leer_bloque(IOBUF, n << 6) != (n << 6)) goto corrupta;
        suma(IOBUF, n << 6);
        HeapRestoreStrs(base, n, IOBUF);
    }
    if (fichero_leer_bloque(IOBUF, 2) != 2 || get16(IOBUF) != io_suma) goto corrupta;
    fichero_desapilar();

    GlobalEnv = genv;
    T_CELL = tcel;
    if (!EvalEnlazar()) goto corrupta_cerrado;
    parser_init();
    hecho();
    return 1;

invalida:
    fichero_desapilar();
    mostrar_error(MSG_IMAGEN_INVALIDA);
    return 0;

corrupta:
    fichero_desapilar();
corrupta_cerrado:
    mostrar_error(MSG_IMAGEN_CORRUPTA);
    EvalReiniciar();
    return 0;
}

/* ---- puertas ------------------------------------------------------------ */

CellIdx IoBuiltin(unsigned int sym, CellIdx args) {
    char nombre[MAXSTRLEN + 1];
    unsigned int libres;

    EvalError = 1;   /* se limpia al final si todo fue bien */

    if (sym == SYM_DIR) {
        if (GetTag(args) != TNIL) {
            mostrar_error(MSG_ARGUMENTOS_INCORRECTOS);
            return NIL_CELL;
        }
        if (!dir_recorrer(1, &libres)) {
            mostrar_error(MSG_IO_DISCO);
            return NIL_CELL;
        }
        EvalError = 0;
        return MakeSym(SYM_VOID);
    }
    if (!nombre_de_args(args, nombre)) {
        mostrar_error(MSG_IO_ESPERA_NOMBRE);
        return NIL_CELL;
    }
    if (sym == SYM_RESTORE) {
        mostrar_error(MSG_RESTORE_SOLO_PROMPT);
        return NIL_CELL;
    }
    /* SAVE dentro de una expresion: sin recolectar basura (no es seguro a
     * mitad de una evaluacion). */
    if (!guardar(nombre)) return NIL_CELL;
    EvalError = 0;
    return T_CELL;
}

int IoNivelSuperior(CellIdx raiz, CellIdx *valor) {
    char nombre[MAXSTRLEN + 1];
    unsigned int op;
    int hecho;

    if (GetTag(raiz) != TPAIR || GetTag(GetCar(raiz)) != TSYM) return 0;
    op = GetSymIdx(GetCar(raiz));
    if (op != SYM_SAVE && op != SYM_RESTORE) return 0;
    if (!nombre_de_args(GetCdr(raiz), nombre)) return 0;   /* ya dara error Eval */

    if (op == SYM_SAVE) {
        CollectGarbage(T_CELL, GlobalEnv);   /* aqui no hay nada vivo fuera de GlobalEnv */
        hecho = guardar(nombre);
    } else {
        hecho = restaurar(nombre);
    }
    EvalError = !hecho;
    *valor = hecho ? T_CELL : NIL_CELL;
    return 1;
}
