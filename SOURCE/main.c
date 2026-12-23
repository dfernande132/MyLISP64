#include <stdio.h>
#include <stdint.h>
#include "petscii_display.h"
#include "errores.h"
#include "inicio.h"
#include "colors.h"
#include "commands.h"
#include "messages.h"
#include "input.h"
#include "numprint.h"
#include "lexer.h"
#include "parser.h"
#include "printer.h"
#include "heap_ops.h"
#include "eval.h"
#include "entrada_multilinea.h"
#include "help.h"
#include "gc.h"
#include "pila_tareas.h"
#include "reu.h"
#include "turbo.h"
#include "io.h"

/* Puerto del procesador ($01). Bits 0-2 = configuracion de memoria. $36
 * quita la ROM BASIC y deja KERNAL y E/S: $A000-$BFFF pasa a ser RAM, que
 * es donde vive symtab (heap_ops.c). Medido con un programa de sonda en
 * VICE: 8192 bytes sin un error, KERNAL e IRQ vivos, y vuelta a BASIC
 * sana restaurando el valor de entrada. */
#define PUERTO_CPU   (*(volatile unsigned char *)0x0001)
#define BASIC_FUERA  0x06

unsigned int ReuBancos = 0;
unsigned int CpuMhz = 0;

/* =========================================================================
 * MyLISP64 - REPL
 * =========================================================================
 * main(): capa de arranque (charset, banner, teclado, REU) y bucle
 * leer-evaluar-imprimir.
 *
 *   - La lectura va por leer_linea() (input.c), no por fgets(): fgets
 *     acaba en CHRIN, que activa el editor de pantalla completo de los
 *     CBM y deja borrar por encima del prompt.
 *   - La conversion PETSCII -> ASCII ocurre en el callback de lectura,
 *     que es LA frontera de entrada: a partir de ahi ningun modulo ve un
 *     byte que no sea ASCII real.
 *   - Se imprime con fputs_ascii()/numprint, no con printf().
 *   - Al salir, `return 0`: se vuelve a BASIC (y por eso hace falta el
 *     #pragma de abajo).
 * ========================================================================= */

#pragma require __preserve_zp

/* -------------------------------------------------------------------------
 * petscii_input_to_ascii()
 * ---------------------------------------------------------------------
 * Frontera de ENTRADA. Tabla derivada MIDIENDO bytes reales del teclado
 * (no de como "deberia" ser PETSCII):
 *   - Tecla SIN Shift  -> byte 65-90    -> +32  (el usuario quiso minuscula)
 *   - Tecla CON Shift  -> byte 193-218  -> -128 (el usuario quiso mayuscula)
 *   - Todo lo demas (digitos, parentesis, comillas, operadores) ya
 *     coincide con ASCII y se deja intacto.
 * Verificado con parentesis, comilla simple y comillas dobles, que es lo
 * que LISP usa en cada linea.
 * ------------------------------------------------------------------- */
static void petscii_input_to_ascii(char *buf, size_t len) {
    size_t i;
    for (i = 0; i < len; i++) {
        unsigned char c = (unsigned char)buf[i];
        if (c >= 65 && c <= 90) {
            buf[i] = (char)(c + 32);
        } else if (c >= 193 && c <= 218) {
            buf[i] = (char)(c - 128);
        }
    }
}

/* --- callbacks del modulo de entrada multilinea ---
 * Este fichero pone el lector de teclado y el prompt; LOAD pone el lector
 * de fichero y NULL en el prompt. */

/* No static: eval.c lo usa para (READ) y (READ-LINE). */
int leer_teclado(char *destino, int max) {
    size_t n = leer_linea(destino, (size_t)max);
    petscii_input_to_ascii(destino, n);
    return 1;   /* el teclado nunca da EOF: siempre hay una linea mas */
}

static void anunciar_prompt(int continuando) {
    INK(COLOR_PROMPT);
    fputs_ascii(continuando ? MSG_PROMPT_CONTINUA : MSG_PROMPT_REPL, stdout);
    INK(COLOR_ENTRADA);
}

static void reportar_error_largo(void) {
    mostrar_error(MSG_EXPRESION_LARGA);
}

/* -------------------------------------------------------------------------
 * atender_comando(): las palabras que NO son expresiones LISP.
 *
 * Se la pasa a LeerExpresionCompleta(), que solo la consulta cuando el
 * acumulador esta vacio -- asi "BYE" o "HELP" a mitad de una expresion
 * multilinea son texto normal, no ordenes.
 *
 * Codigos: 0 no es comando, 1 salir, 2 atendido (ver
 * entrada_multilinea.h). La ACCION vive aqui, en el REPL, y no en
 * commands.c, que solo compara palabras.
 * ------------------------------------------------------------------- */
static int atender_comando(const char *linea) {
    if (es_comando_bye(linea)) {
        return 1;
    }
    if (es_comando_help(linea)) {
        help_mostrar();
        return 2;
    }
    if (es_comando_turbo(linea)) {
        int t = turbo_activar();
        INK(COLOR_INSTRUC);
        if (t == TURBO_HECHO) {
            fputs_ascii(MSG_TURBO_OK, stdout);
            print_udec((unsigned long)cpu_mhz());
            fputs_ascii(MSG_CPU_MHZ, stdout);
        } else if (t == TURBO_SIN_EFECTO) {
            fputs_ascii(MSG_TURBO_SINEFECTO, stdout);
        } else {
            fputs_ascii(MSG_TURBO_NO, stdout);
        }
        putchar('\n');
        INK(COLOR_ENTRADA);
        return 2;
    }
    return 0;
}

/* 1.5.1: agotar memoria (celdas, tablas de simbolos/cadenas o pila de
 * tareas) ya no cierra el interprete. Un solo texto para las tres causas.
 * Se llama solo a nivel de prompt: vacia la pila de tareas, borra las
 * senales de error y recolecta lo que quedo suelto, y la sesion sigue. */
static void recuperar_memoria(void) {
    mostrar_error(MSG_SIN_MEMORIA);
    HeapError = 0;
    ErrorFlag = 0;
    EvalError = 0;
    PilaTareasInit();
    CollectGarbage(T_CELL, GlobalEnv);
}

int main(void) {
    CellIdx raiz, valor;
    int r;
    unsigned char puerto_al_entrar;

    c64_set_lowercase_charset();

    /* La REU es obligatoria: el heap entero vive en ella. Sin REU, o con
     * menos de 512 KB, se dice y se vuelve a BASIC sin haber
     * tocado nada. Los dos mensajes van en MAYUSCULAS en los dos idiomas y
     * por fputs_ascii() como todos. */
    if (!reu_presente()) {
        fputs_ascii(MSG_REU_AUSENTE, stdout);
        putchar('\n');
        return 0;
    }
    ReuBancos = reu_bancos();
    if (ReuBancos < REU_BANCOS_NECESARIOS) {
        fputs_ascii(MSG_REU_PEQUENA, stdout);
        putchar('\n');
        return 0;
    }
    reu_init();

    /* BASIC fuera ANTES de heap_ops_init()/eval_init(), que ya internan
     * simbolos en symtab ($A000). Se restaura justo antes de cada return
     * de aqui abajo: despues de main() el runtime de C ya no toca esa
     * zona (c64-mylisp64.scm explica por que cstack y zdata no estan ahi). */
    puerto_al_entrar = PUERTO_CPU;
    PUERTO_CPU = (unsigned char)((puerto_al_entrar & 0xf8) | BASIC_FUERA);

    CpuMhz = cpu_mhz();
    mostrar_inicio();

    heap_ops_init();
    parser_init();
    eval_init();

    for (;;) {
        /* LeerExpresionCompleta acumula lineas hasta que los parentesis
         * balancean, pinta "> " o ".. " segun corresponda, y deja la
         * expresion lista en el lexer (SetLine). Devuelve -1 si la
         * linea era BYE con el acumulador vacio -- "BYE" a mitad de una
         * expresion multilinea es texto normal, no una orden de salir. */
        r = LeerExpresionCompleta(leer_teclado, atender_comando,
                                  anunciar_prompt, reportar_error_largo);
        if (r <= 0) break;

        /* parser_init() por expresion, no solo al arrancar: ademas de
         * internar QUOTE, pone a cero el contador de profundidad. Una
         * expresion abortada a medias por un error lexico puede dejarlo
         * descuadrado (parser.h). */
        parser_init();
        ErrorFlag = 0;
        NextToken();
        if (LastType == TOK_EOF) continue;   /* linea vacia */

        raiz = ParseExpr();

        if (HeapError) {   /* 1.5.1: tabla de simbolos/celdas agotadas al leer */
            recuperar_memoria();
            continue;
        }

        if (ErrorFlag) {
            /* El mensaje concreto ya lo mostro el lexer o el parser --
             * aqui solo se restaura la tinta y se sigue. Un error NO
             * termina la sesion. */
            INK(COLOR_ENTRADA);
            continue;
        }

        if (LastType != TOK_EOF) {
            /* Sobraba texto despues de la expresion. LastText es dato
             * ASCII de tiempo de ejecucion -> fputs_ascii. */
            mostrar_error_dato(MSG_ERROR_LEXICO, LastText);
            continue;
        }

        EvalError = 0;
        if (!IoNivelSuperior(raiz, &valor)) {   /* v1.5: SAVE/RESTORE literales */
            valor = Eval(raiz, GlobalEnv);
        }

        if (HeapError) {   /* 1.5.1: sin memoria durante la evaluacion */
            recuperar_memoria();
            continue;
        }

        if (!EvalError) {
            /* EsVoid: DISPLAY/NEWLINE y el grupo STATUS/CLEAN/NEW/SYMBOLS
             * devuelven VOID porque ya han impreso ellos -- imprimir el
             * resultado ademas seria un doble eco. */
            if (!EsVoid(valor)) {
                INK(COLOR_RESULTADO);
                PrintExpr(valor);
                putchar('\n');
                INK(COLOR_ENTRADA);
            }
        }
        /* si EvalError esta activo, el mensaje especifico ya se mostro
         * dentro del evaluador -- no hace falta un aviso generico */
        INK(COLOR_ENTRADA);

        /* GC automatico y silencioso ENTRE iteraciones del REPL, nunca a
         * mitad de una evaluacion: aqui no queda nada vivo salvo lo que
         * cuelga de GlobalEnv. Umbral 80%, el mismo que usa LOAD.
         *
         * Hace falta de verdad: sin recolectar entre expresiones el heap
         * llega al 87% con una bateria de pruebas. */
        if (DeberiaDispararseGC(80)) {
            CollectGarbage(T_CELL, GlobalEnv);
        }

        if (HeapError) {
            recuperar_memoria();
        }
    }

    INK(COLOR_INSTRUC);
    putchar('\n');
    fputs_ascii(MSG_HASTA_PRONTO, stdout);
    putchar('\n');
    INK(COLOR_ENTRADA);

    PUERTO_CPU = puerto_al_entrar;   /* BASIC otra vez dentro */
    return 0;
}
