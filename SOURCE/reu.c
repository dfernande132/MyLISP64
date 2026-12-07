#include "reu.h"

/* =========================================================================
 * MyLISP64 - Acceso a la REU (parte en C)
 * =========================================================================
 * Ver reu.h. El mecanismo (registros, ordenes, deteccion) se midio en VICE
 * con REU de 512 KB: deteccion, 8 bancos, 0 bytes malos con autoload en
 * los bancos 0-3 y con la IRQ del KERNAL activa.
 *
 * REGISTROS (REC de la 17xx):
 *   $DF01       orden. $90 stash, $91 fetch, inmediatas.
 *               $B0 / $B1 = las mismas con AUTOLOAD (bit 5).
 *   $DF02-$DF03 direccion en el C64
 *   $DF04-$DF06 direccion en la REU (bajo, alto, banco)
 *   $DF07-$DF08 longitud
 *   $DF0A       control de direcciones (0 = las dos avanzan)
 *
 * AUTOLOAD: al acabar la transferencia, direcciones y longitud vuelven al
 * valor que se les escribio. Las rutinas de celda se apoyan en eso: dan
 * por hecho que la direccion C64 apunta a reu_celda y que la longitud es
 * la de una celda, y solo escriben la direccion REU y la orden.
 *
 * INVARIANTE DE ESTE FICHERO: toda funcion que toque $DF02/$DF03/$DF07/
 * $DF08 los deja, al volver, como los dejo reu_init(). Las genericas
 * (reu_fetch/reu_stash) lo cumplen llamando a reu_init() al final.
 *
 * $DF06 (banco): en la REU 1750 real solo existen los bits 2-0 y los
 * demas se LEEN a 1 (medido en VICE a 512 KB: se escribe 0, se lee $F8).
 * Aqui nunca se lee ese registro para decidir nada.
 * ========================================================================= */

unsigned char reu_celda[REU_TAM_CELDA];

/* ------------------------------------------------------------------ C64 */

#define REG(a)      (*(volatile unsigned char *)(a))

#define REU_ORDEN     0xdf01
#define REU_C64_BAJO  0xdf02
#define REU_C64_ALTO  0xdf03
#define REU_DIR_BAJO  0xdf04
#define REU_DIR_ALTO  0xdf05
#define REU_DIR_BANCO 0xdf06
#define REU_LON_BAJO  0xdf07
#define REU_LON_ALTO  0xdf08
#define REU_CONTROL   0xdf0a

#define ORDEN_STASH       0x90
#define ORDEN_FETCH       0x91

unsigned char reu_presente(void) {
    REG(REU_DIR_BAJO) = 0x55;
    REG(REU_DIR_ALTO) = 0xaa;
    if (REG(REU_DIR_BAJO) != 0x55) return 0;
    if (REG(REU_DIR_ALTO) != 0xaa) return 0;
    REG(REU_DIR_BAJO) = 0xaa;
    if (REG(REU_DIR_BAJO) != 0xaa) return 0;
    return 1;
}

void reu_init(void) {
    unsigned int dir = (unsigned int)reu_celda;

    REG(REU_C64_BAJO) = (unsigned char)(dir & 0xff);
    REG(REU_C64_ALTO) = (unsigned char)(dir >> 8);
    REG(REU_LON_BAJO) = REU_TAM_CELDA;
    REG(REU_LON_ALTO) = 0;
    REG(REU_CONTROL)  = 0;
}

/* Transferencia generica SIN autoload. 'dir' es de 19 bits utiles: se
 * parte en tres bytes con desplazamientos (ver reu.h sobre multiplicar). */
static void transferir(unsigned char orden, unsigned int c64,
                       unsigned long dir, unsigned int n) {
    unsigned int bajo = (unsigned int)(dir & 0xffffUL);
    unsigned char banco = (unsigned char)(dir >> 16);

    REG(REU_C64_BAJO)  = (unsigned char)(c64 & 0xff);
    REG(REU_C64_ALTO)  = (unsigned char)(c64 >> 8);
    REG(REU_DIR_BAJO)  = (unsigned char)(bajo & 0xff);
    REG(REU_DIR_ALTO)  = (unsigned char)(bajo >> 8);
    REG(REU_DIR_BANCO) = banco;
    REG(REU_LON_BAJO)  = (unsigned char)(n & 0xff);
    REG(REU_LON_ALTO)  = (unsigned char)(n >> 8);
    REG(REU_CONTROL)   = 0;
    REG(REU_ORDEN)     = orden;          /* la CPU se para durante la copia */

    reu_init();                          /* invariante: ver cabecera */
}

void reu_fetch(void *c64, unsigned long dir, unsigned int n) {
    transferir(ORDEN_FETCH, (unsigned int)c64, dir, n);
}

void reu_stash(const void *c64, unsigned long dir, unsigned int n) {
    transferir(ORDEN_STASH, (unsigned int)c64, dir, n);
}

/* Tamano. Se escribe el numero de banco en el byte 0 de cada banco, del
 * 255 al 0. Con N bancos reales el registro de banco da la vuelta, y cada
 * banco acaba guardando el MENOR de sus alias: su propio numero. Leyendo
 * del 0 hacia arriba, el primero que no devuelve su numero es un alias y
 * su indice es N. Probado en VICE: con 512 KB da 8. */
unsigned int reu_bancos(void) {
    static unsigned char v;
    unsigned int b, n;

    b = 256;
    while (b != 0) {
        b--;
        v = (unsigned char)b;
        reu_stash(&v, (unsigned long)b << 16, 1);
    }
    for (n = 0; n < 256; n++) {
        v = (unsigned char)(n ^ 0xff);
        reu_fetch(&v, (unsigned long)n << 16, 1);
        if (v != (unsigned char)n) break;
    }
    return n;
}


