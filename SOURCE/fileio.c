#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <calypsi/intrinsics6502.h>
#include "fileio.h"

/* =========================================================================
 * Rutinas del KERNAL usadas aqui. Todas por direccion fija, igual que
 * KERNAL_GETIN en input.c y CHROUT en stub_write.c del SDK.
 *
 *   $FFBA SETLFS   fichero logico / dispositivo / direccion secundaria
 *   $FFBD SETNAM   nombre de fichero (longitud + puntero)
 *   $FFC0 OPEN     abre el fichero logico ya preparado
 *   $FFC3 CLOSE    cierra el fichero logico
 *   $FFC6 CHKIN    hace de ese fichero el canal de ENTRADA
 *   $FFCC CLRCHN   devuelve los canales a teclado/pantalla
 *   $FFCF CHRIN    lee un byte del canal de entrada
 *   $FFB7 READST   registro de estado del KERNAL
 *
 * SETLFS y SETNAM NO se pueden llamar con un puntero a funcion desde C:
 * esperan sus argumentos en los registros A/X/Y. Para esas dos se usan las
 * envolturas de las bibliotecas de Calypsi para C64, declaradas aqui con la MISMA firma que su cabecera
 * interna -- la firma es lo que fija en que registro entra cada
 * argumento, asi que se copia literal, no se reescribe. Lo mismo con
 * __chkin.
 * ========================================================================= */

extern void    __set_filename(const char *, uint8_t len);
extern uint8_t __set_logical_file(uint8_t fd, uint8_t device,
                                  uint8_t secondary);
extern bool    __chkin(uint8_t fd);
extern bool    __chkout(uint8_t fd);

typedef bool          (*kernal_abrir_t)(void);
typedef void          (*kernal_cerrar_t)(uint8_t);
typedef void          (*kernal_nada_t)(void);
typedef unsigned char (*kernal_byte_t)(void);
typedef void          (*kernal_salida_t)(unsigned char);

#define KERNAL_OPEN    ((kernal_abrir_t)  0xffc0)
#define KERNAL_CLOSE   ((kernal_cerrar_t) 0xffc3)
#define KERNAL_CLRCHN  ((kernal_nada_t)   0xffcc)
#define KERNAL_CHRIN   ((kernal_byte_t)   0xffcf)
#define KERNAL_READST  ((kernal_byte_t)   0xffb7)
#define KERNAL_CHROUT  ((kernal_salida_t) 0xffd2)

/* Bits de READST que nos interesan. */
#define ST_EOF               0x40
#define ST_ERROR_LECTURA     0x02
#define ST_DISPOSITIVO_AUSENTE 0x80

/* Fichero logico y direccion secundaria. El 2 es el convenio de toda la
 * vida en Commodore para leer un fichero de datos: la secundaria 0 esta
 * reservada para LOAD y la 1 para SAVE, cualquier otra (2-14) abre un
 * canal de datos normal. */
#define FICHERO_LOGICO_BASE 2
#define DIRECCION_SECUNDARIA 2

static const unsigned char logico = FICHERO_LOGICO_BASE;
/* Para reabrir el fichero de un LOAD tras un SAVE o un DIR (ver
 * fichero_apilar): nombre y bytes ya consumidos. posicion es de 16 bits: un
 * LOAD de mas de 65535 bytes no se podria retomar. */
#define LARGO_NOMBRE 64     /* MAXSTRLEN + 1 */
static char nombre_abierto[LARGO_NOMBRE];
static unsigned int posicion = 0;
static unsigned char estado_ultimo = 0;
static int hay_fichero_abierto = 0;
static int agotado = 0;   /* 1 tras la lectura que devolvio el ultimo byte */

/* Byte leido por la sonda de apertura y todavia sin entregar. Ver
 * fichero_abrir(). */
static unsigned char byte_adelantado = 0;
static int hay_byte_adelantado = 0;

int fichero_abrir_sec(const char *nombre, unsigned char dispositivo,
                      unsigned char secundaria) {
    if (hay_fichero_abierto) {
        fichero_cerrar();
    }

    estado_ultimo = 0;
    agotado = 0;


    __set_logical_file(logico, dispositivo, secundaria);
    __set_filename(nombre, (uint8_t)strlen(nombre));

    /* __kernel_call_failed() es un intrinseco de Calypsi
     * (calypsi/intrinsics6502.h) que mira el acarreo despues de la
     * llamada al KERNAL. */
    if (__kernel_call_failed(KERNAL_OPEN())) {
        estado_ultimo = KERNAL_READST();
        KERNAL_CLOSE(logico);
        return 0;
    }
    estado_ultimo = KERNAL_READST();
    if (estado_ultimo != 0) {
        KERNAL_CLOSE(logico);
        return 0;
    }

    /* =====================================================================
     * SONDA DE UN BYTE. Ni el acarreo ni READST detectan un fichero que no
     * existe. Medido en el emulador Xemu del MEGA65 (comportamiento del DOS
     * estandar de Commodore; no re-medido en un C64):
     *
     *     dev 8, NOEXISTE.TXT  ->  OPEN FALLO=000,  ST TRAS OPEN=000
     *                              primer CHRIN: BYTE=000, ST=066
     *
     * O sea: en Commodore el DOS ACEPTA el OPEN de un fichero inexistente
     * y guarda el error en su canal de error (secundario 15), que nadie
     * consulta. El unico sitio donde el fallo aparece es el PRIMER CHRIN,
     * con ST=066 = 0x40 (EOF) | 0x02 (error de lectura).
     *
     * Sin esta sonda, fichero_abrir() devolveria 1 para un fichero que no
     * existe y el que llamaba seguiria adelante como si nada.
     *
     * Se lee un byte y se GUARDA para entregarlo en la primera lectura de
     * verdad, en vez de cerrar y reabrir: cuesta una variable y no una
     * ronda mas de OPEN/CLOSE por el bus.
     *
     * CASO SIN PROBAR, anotado en vez de dado por hecho: un fichero de
     * CERO bytes. Ahi el primer CHRIN deberia dar ST=0x40 sin el 0x02, y
     * este codigo entregaria un byte basura como si fuera contenido. No se
     * ha medido; ningun fichero de los ejemplos es vacio. Si algun dia
     * importa, se mide antes de tocar nada.
     * ===================================================================== */
    hay_byte_adelantado = 0;

    if (__kernel_call_failed(__chkin(logico))) {
        estado_ultimo = KERNAL_READST();
        KERNAL_CLRCHN();
        KERNAL_CLOSE(logico);
        return 0;
    }

    byte_adelantado = KERNAL_CHRIN();
    estado_ultimo = KERNAL_READST();
    KERNAL_CLRCHN();

    if (estado_ultimo & (ST_ERROR_LECTURA | ST_DISPOSITIVO_AUSENTE)) {
        KERNAL_CLOSE(logico);
        return 0;   /* no existe, o no se puede leer */
    }

    hay_byte_adelantado = 1;
    if (estado_ultimo & ST_EOF) {
        agotado = 1;   /* fichero de un solo byte: ese byte ya esta leido */
    }

    hay_fichero_abierto = 1;
    return 1;
}

int fichero_abrir(const char *nombre, unsigned char dispositivo) {
    strcpy(nombre_abierto, nombre);   /* load.c y help.c: 63 como mucho */
    posicion = 0;
    return fichero_abrir_sec(nombre, dispositivo, DIRECCION_SECUNDARIA);
}

void fichero_cerrar(void) {
    KERNAL_CLRCHN();
    KERNAL_CLOSE(logico);
    hay_fichero_abierto = 0;
    agotado = 0;
    hay_byte_adelantado = 0;
}

/* LECTURA POR LINEA: UN solo CHKIN y UN solo CLRCHN por linea.
 *
 * CHKIN manda TALK+direccion secundaria por el bus IEC y CLRCHN manda
 * UNTALK; cada par cuesta un cambio de sentido del bus, lo mas lento del
 * protocolo. Hacerlo por byte (un CHKIN/CLRCHN por CHRIN) es el peor
 * caso en un C64 a 1 MHz por IEC. Aqui el canal queda activo mientras se acumula la linea; entre CHRIN y
 * CHRIN solo se llama a READST, que no toca el bus.
 *
 * Mientras el canal esta activo NO se escribe por pantalla (CHROUT
 * iria al fichero): este bucle solo mueve bytes a 'destino'. El CLRCHN
 * va siempre antes de volver.
 *
 * EOF: el convenio Commodore es que CHRIN marca ST=0x40 (EOI) AL DEVOLVER
 * EL ULTIMO BYTE, no en la llamada siguiente. Ese byte SI vale: se guarda
 * y se marca 'agotado' para que la llamada siguiente corte. Descartarlo
 * solo se notaria en un fichero cuya ultima linea no acabe en salto de
 * linea. */
static int leer_linea_real(char *destino, int max) {
    int j = 0;
    int fin = 0;          /* 1 = linea terminada por CR/LF */
    unsigned char c;

    destino[0] = '\0';

    if (!hay_fichero_abierto) {
        return 0;
    }

    /* Byte adelantado por la sonda de apertura: es el primero de la
     * primera linea. Va ANTES de mirar 'agotado' (fichero de 1 byte). */
    if (hay_byte_adelantado) {
        hay_byte_adelantado = 0;
        c = byte_adelantado;
        posicion++;
        if (c == 10 || c == 13) {
            destino[0] = '\0';
            return 1;
        }
        if (j < max - 1) {
            destino[j++] = (char)c;
        }
    }

    if (!agotado) {
        if (__kernel_call_failed(__chkin(logico))) {
            estado_ultimo = KERNAL_READST();
            KERNAL_CLRCHN();
            agotado = 1;
        } else {
            while (!fin) {
                c = KERNAL_CHRIN();
                estado_ultimo = KERNAL_READST();

                if (estado_ultimo & (ST_ERROR_LECTURA | ST_DISPOSITIVO_AUSENTE)) {
                    agotado = 1;
                    break;
                }

                posicion++;
                if (c == 10 || c == 13) {
                    /* CR+LF se resuelve solo: el LF siguiente abre una
                     * linea vacia que entrada_multilinea.c ignora. */
                    fin = 1;
                } else if (j < max - 1) {
                    destino[j++] = (char)c;
                }
                /* linea mas larga que 'max': se trunca en silencio; el
                 * aviso lo da LeerExpresionCompleta() */

                if (estado_ultimo & ST_EOF) {
                    agotado = 1;   /* este byte SI valia */
                    break;
                }
            }
            KERNAL_CLRCHN();
        }
    } else if (j == 0) {
        return 0;
    }

    destino[j] = '\0';
    return (fin || j > 0) ? 1 : 0;   /* ultima linea sin salto final */
}

/* SAVE y DIR dentro de un LOAD. En la 1581, leer "$" con otro fichero
 * abierto corta el LOAD, asi que no se deja abierto: fichero_apilar() cierra
 * el del LOAD y fichero_desapilar() lo reabre y salta lo ya leido. No hay
 * ningun byte a medias: se suspende entre dos lineas. Va en "program" y no en
 * code_io, donde queda poco sitio. */
static unsigned char suspendido;    /* 0 no habia, 1 reabrir, 2 ya agotado */

void fichero_apilar(void) {
    suspendido = 0;
    if (hay_fichero_abierto) {
        suspendido = (agotado && !hay_byte_adelantado) ? 2 : 1;
        fichero_cerrar();
    }
}

/* Tira 'n' bytes del fichero recien reabierto, con un solo CHKIN: a trozos,
 * cada cambio de sentido del bus cuesta mas que los datos. 0 si no llega. */
static int saltar(unsigned int n) {
    if (n != 0 && hay_byte_adelantado) {
        hay_byte_adelantado = 0;
        n--;
    }
    if (n == 0) {
        return 1;
    }
    if (__kernel_call_failed(__chkin(logico))) {
        KERNAL_CLRCHN();
        return 0;
    }
    while (n != 0) {
        KERNAL_CHRIN();
        estado_ultimo = KERNAL_READST();
        if (estado_ultimo & (ST_ERROR_LECTURA | ST_DISPOSITIVO_AUSENTE)) {
            break;
        }
        n--;
        if (estado_ultimo & ST_EOF) {
            agotado = 1;
            break;
        }
    }
    KERNAL_CLRCHN();
    return n == 0;
}

int fichero_desapilar(void) {
    fichero_cerrar();   /* el anidado */
    if (suspendido == 1) {
        if (fichero_abrir_sec(nombre_abierto, FICHERO_DISPOSITIVO_DISCO,
                              DIRECCION_SECUNDARIA) && saltar(posicion)) {
            return 1;
        }
        hay_fichero_abierto = 1;    /* el LOAD acaba aqui */
        hay_byte_adelantado = 0;
        agotado = 1;
        return 0;
    }
    if (suspendido == 2) {
        hay_fichero_abierto = 1;
        agotado = 1;
    }
    return 1;
}

#pragma clang section text="code_io" rodata="cdata_io"

/* v1.5. Lectura de bytes sin interpretar. Misma mecanica que
 * leer_linea_real(): primero el byte de la sonda, luego un solo CHKIN para
 * todo el bloque, y EOF = ST 0x40 AL DEVOLVER el ultimo byte (ese byte
 * vale). */
unsigned int fichero_leer_bloque(unsigned char *destino, unsigned int n) {
    unsigned int j = 0;
    unsigned char c;

    if (!hay_fichero_abierto) {
        return 0;
    }
    if (hay_byte_adelantado && n > 0) {
        hay_byte_adelantado = 0;
        destino[j++] = byte_adelantado;
    }
    if (!agotado && j < n) {
        if (__kernel_call_failed(__chkin(logico))) {
            estado_ultimo = KERNAL_READST();
            KERNAL_CLRCHN();
            agotado = 1;
            return j;
        }
        while (j < n) {
            c = KERNAL_CHRIN();
            estado_ultimo = KERNAL_READST();
            if (estado_ultimo & (ST_ERROR_LECTURA | ST_DISPOSITIVO_AUSENTE)) {
                agotado = 1;
                break;
            }
            destino[j++] = c;
            if (estado_ultimo & ST_EOF) {
                agotado = 1;
                break;
            }
        }
        KERNAL_CLRCHN();
    }
    return j;
}

/* ---- escritura (v1.5) ---------------------------------------------------
 * Fichero logico 3, secundaria 3. El canal de SALIDA solo esta activo
 * durante cada fichero_escribir(): CHKOUT redirige CHROUT, y entre llamada
 * y llamada hay que poder pintar por pantalla. */
#define ESCRITURA_LOGICO      3
#define ESCRITURA_SECUNDARIA  3
#define CANAL_ERRORES        15

int fichero_escribir_abrir(const char *nombre_dos) {
    __set_logical_file(ESCRITURA_LOGICO, FICHERO_DISPOSITIVO_DISCO,
                       ESCRITURA_SECUNDARIA);
    __set_filename(nombre_dos, (uint8_t)strlen(nombre_dos));
    if (__kernel_call_failed(KERNAL_OPEN()) || KERNAL_READST() != 0) {
        KERNAL_CLOSE(ESCRITURA_LOGICO);
        return 0;
    }
    return 1;
}

int fichero_escribir(const unsigned char *origen, unsigned int n) {
    unsigned int i;
    unsigned char st;

    if (__kernel_call_failed(__chkout(ESCRITURA_LOGICO))) {
        KERNAL_CLRCHN();
        return 0;
    }
    for (i = 0; i < n; i++) {
        KERNAL_CHROUT(origen[i]);
    }
    st = KERNAL_READST();
    KERNAL_CLRCHN();
    return (st & (ST_DISPOSITIVO_AUSENTE | 0x03)) == 0;
}

static unsigned char canal_errores_abierto = 0;

/* Al salir del interprete: el canal de errores se deja abierto durante la
 * sesion (ver fichero_escribir_cerrar) y se cierra aqui. */
void fichero_fin(void) {
    if (canal_errores_abierto) {
        KERNAL_CLOSE(CANAL_ERRORES);
        canal_errores_abierto = 0;
    }
}

int fichero_escribir_cerrar(void) {
    unsigned char d0, d1;
    int ok = 0;

    KERNAL_CLOSE(ESCRITURA_LOGICO);

    /* Canal de errores del DOS: "00, OK,00,00". Se abre UNA vez y no se
     * cierra: cerrar el 15 cierra en la unidad todos los ficheros, incluido
     * el de un LOAD en curso. Se lee el mensaje entero, hasta el CR. */
    if (!canal_errores_abierto) {
        __set_logical_file(CANAL_ERRORES, FICHERO_DISPOSITIVO_DISCO, CANAL_ERRORES);
        __set_filename("", 0);
        if (__kernel_call_failed(KERNAL_OPEN())) {
            /* un OPEN fallido deja la entrada en la tabla del KERNAL */
            KERNAL_CLOSE(CANAL_ERRORES);
        } else {
            canal_errores_abierto = 1;
        }
    }
    if (canal_errores_abierto &&
        !__kernel_call_failed(__chkin(CANAL_ERRORES))) {
        d0 = KERNAL_CHRIN();
        /* codigos 00-19 son informativos; 20 en adelante, error */
        ok = (d0 == '0' || d0 == '1');
        do {
            d1 = KERNAL_CHRIN();
        } while (d1 != 13 && KERNAL_READST() == 0);
    }
    KERNAL_CLRCHN();
    return ok;
}

#pragma clang section text="" rodata=""

#ifdef PERFIL
unsigned long perfil_disco = 0;    /* jiffies dentro de fichero_leer_linea */
unsigned long perfil_lineas = 0;

unsigned long perfil_jiffies(void) {
    volatile unsigned char *p = (volatile unsigned char *)0x00A0;
    unsigned char a, b, c, a2;
    do { a = p[0]; b = p[1]; c = p[2]; a2 = p[0]; } while (a != a2);
    return ((unsigned long)a << 16) | ((unsigned long)b << 8) | c;
}

int fichero_leer_linea(char *destino, int max) {
    unsigned long t0 = perfil_jiffies();
    int r = leer_linea_real(destino, max);
    perfil_disco += perfil_jiffies() - t0;
    perfil_lineas++;
    return r;
}
#else
int fichero_leer_linea(char *destino, int max) {
    return leer_linea_real(destino, max);
}
#endif
