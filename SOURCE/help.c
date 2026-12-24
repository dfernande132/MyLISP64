#include "consola.h"
#include "help.h"
#include "fileio.h"
#include "colors.h"
#include "petscii_display.h"
#include "messages.h"   /* MSG_FICHERO_NO_ENCONTRADO */

/* =========================================================================
 * MyLISP64 - Volcado de ficheros de texto a pantalla (ver help.h)
 * =========================================================================
 * GETIN ($FFE4), misma tecnica exacta que input.c -- puntero a funcion a
 * direccion fija, sin ensamblado en linea. No se reutiliza leer_linea()
 * de input.c porque aqui hace falta UNA tecla cualquiera, no una linea
 * terminada en RETURN.
 * ========================================================================= */

#define KERNAL_GETIN ( (unsigned char (*)(void)) 0xffe4 )

#define HELP_FICHERO "HELP.INI"

/* Lineas de texto por pantalla antes de pausar. La pantalla del C64 es
 * de 40x25; se dejan 3 de margen para el aviso de "pulsa una tecla" y para
 * no perder la primera linea al hacer scroll. */
#define LINEAS_POR_PANTALLA 22

/* MARCAS AL PRINCIPIO DE LINEA. La marca no se imprime nunca.
 *
 *   '='  titulo: la linea entera en COLOR_SUBTITULO (blanco).
 *   '*'  cabecera de categoria: la linea entera en COLOR_CABECERA
 *        (verde claro).
 *   '#'  arte de bloques: cada '#' del resto de la linea se dibuja
 *        como una CELDA MACIZA en COLOR_TITULO, y un '~' cambia a
 *        COLOR_TITULO_ACENTO para lo que quede de linea.
 *
 * Son EXCLUYENTES: una linea es titulo, o cabecera, o arte (combinarlas
 * costaria mas codigo y no hace falta).
 *
 * POR QUE UNA MARCA Y NO LOS BYTES CRUDOS EN EL FICHERO: el 18 y el 146
 * se pueden meter tal cual en BANNER.INI y funcionarian SIN tocar este
 * fichero -- ascii_a_petscii_pantalla() solo traduce 65-90 y 97-122 y
 * todo lo demas pasa intacto. Pero el 146 esta por encima de 127: el
 * primer editor que reabra el fichero como UTF-8 y lo vuelva a guardar
 * lo parte en dos bytes y revienta el banner en silencio. Eso destruye
 * justo la propiedad por la que el texto se saca al disco -- "editarlo
 * con cualquier editor". Con la marca, los .INI siguen siendo ASCII puro.
 *
 * Y deja la puerta abierta: el formato es un sistema de marcas por linea,
 * asi que una cuarta marca encaja igual sin rehacer nada de esto. */
#define MARCA_TITULO   '='
#define MARCA_CABECERA '*'
#define MARCA_BLOQUES  '#'
#define MARCA_ACENTO   '~'

/* Video inverso del editor de pantalla del KERNAL. NO es un glifo: es el
 * bit 7 del codigo de pantalla, asi que un espacio en inverso sale como
 * celda maciza con la tinta actual en CUALQUIERA de los dos bancos de
 * fuente. Los graficos PETSCII $A0-$BF no valen: solo existen en
 * MAYUSCULAS+GRAFICOS y MyLISP64 arranca en MINUSCULAS+MAYUSCULAS. */
#define PETSCII_RVS_ON   18
#define PETSCII_RVS_OFF 146

/* 40 columnas mas el terminador. static, no local: no consume cstack.
 * mostrar_inicio() y help_mostrar() nunca estan activas a la vez. */
static char linea[41];   /* 40 columnas: las lineas mas largas de
                          * HELP.INI y BANNER.INI se truncan */

static void esperar_tecla(void) {
    unsigned char c;
    do {
        c = KERNAL_GETIN();
    } while (c == 0);
}

int volcar_fichero(const char *nombre, int paginar) {
    int i;
    int en_pantalla = 0;
    int marcada;
    int bloques;
    int inverso;

    if (!fichero_abrir(nombre, FICHERO_DISPOSITIVO_DISCO)) {
        return 0;
    }

    while (fichero_leer_linea(linea, (int)sizeof(linea))) {
        i = 0;
        inverso = 0;
        bloques = 0;
        marcada = 1;
        /* La tinta se fija AQUI, en CADA linea marcada, y no una sola vez
         * antes del bloque: la tinta del editor de pantalla es estado
         * GLOBAL y el salto de linea no la restaura, asi que un '~' en la
         * primera linea de un banner dejaria el acento activo para todas
         * las siguientes. Es un fallo que ya se dio una vez. */
        switch (linea[0]) {
        case MARCA_TITULO:   INK(COLOR_SUBTITULO); break;
        case MARCA_CABECERA: INK(COLOR_CABECERA);  break;
        case MARCA_BLOQUES:  INK(COLOR_TITULO); bloques = 1; break;
        default:             marcada = 0; break;
        }
        if (marcada) {
            i = 1;   /* la marca no se imprime */
        }

        /* Byte a byte y con la traduccion de siempre. No se usa
         * fputs_ascii() para poder empezar en i, que salta la marca. */
        while (linea[i] != '\0') {
            if (bloques) {
                if (linea[i] == MARCA_BLOQUES) {
                    /* Los bloques seguidos se agrupan bajo UN solo par
                     * RVS ON/OFF: "#######" son 9 bytes a CHROUT y no 21,
                     * y el editor de pantalla cambia de estado lo menos
                     * posible. */
                    if (!inverso) {
                        con_putchar((char)PETSCII_RVS_ON);
                        inverso = 1;
                    }
                    con_putchar(' ');
                    i++;
                    continue;
                }
                if (inverso) {
                    con_putchar((char)PETSCII_RVS_OFF);
                    inverso = 0;
                }
                if (linea[i] == MARCA_ACENTO) {
                    INK(COLOR_TITULO_ACENTO);
                    i++;
                    continue;
                }
            }
            con_putchar(ascii_a_petscii_pantalla(linea[i]));
            i++;
        }

        if (inverso) {
            con_putchar((char)PETSCII_RVS_OFF);
        }
        if (marcada) {
            INK(COLOR_ENTRADA);
        }
        con_putchar('\n');

        if (paginar) {
            en_pantalla++;
            if (en_pantalla >= LINEAS_POR_PANTALLA) {
                INK(COLOR_INSTRUC);
                fputs_ascii(MSG_PULSA_TECLA);
                INK(COLOR_ENTRADA);
                esperar_tecla();
                con_putchar('\n');
                en_pantalla = 0;
            }
        }
    }

    fichero_cerrar();
    return 1;
}

void help_mostrar(void) {
    con_putchar('\n');

    if (!volcar_fichero(HELP_FICHERO, 1)) {
        /* Sin fichero no se inventa nada: se dice cual falta y ya esta.
         * Una ayuda reducida compilada seria volver a meter en la ventana
         * justo lo que este mecanismo saca de ella. */
        INK(COLOR_ERROR);
        fputs_ascii(MSG_FICHERO_NO_ENCONTRADO);
        fputs_ascii(HELP_FICHERO);
        con_putchar('\n');
        INK(COLOR_ENTRADA);
    }
}
