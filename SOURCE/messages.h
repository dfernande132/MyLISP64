#ifndef MESSAGES_H
#define MESSAGES_H

/* -------------------------------------------------------------------------
 * MyLISP64 - Mensajes de texto (solo para MOSTRAR en pantalla).
 *
 * Aqui solo se DECLARAN; messages_es.c y messages_en.c dan el valor, cada
 * uno en su idioma, y el Makefile decide cual se enlaza en tiempo de
 * COMPILACION (IDIOMA), nunca en tiempo de ejecucion. Por defecto: en
 * (coherente con que las palabras del propio lenguaje -- DEFUN, COND,
 * LOAD -- son inglesas).
 *
 * IMPORTANTE: estas cadenas son solo para mostrar, NUNCA para comparar
 * contra la entrada del usuario; se imprimen con fputs_ascii(). Para
 * palabras que se comparan, ver commands.h.
 * ------------------------------------------------------------------- */

/* --- banner --- */
extern const char MSG_TITULO[];         /* linea bajo el arte ASCII */
extern const char MSG_VERSION[];        /* linea de version/etapa */
extern const char MSG_COPYRIGHT[];
extern const char MSG_INSTRUCCIONES[];  /* que hacer */
extern const char MSG_ESCRIBE_BYE[];    /* como salir */

/* --- REPL --- */
extern const char MSG_PROMPT_REPL[];     /* "> "  */
extern const char MSG_PROMPT_CONTINUA[]; /* ".. " -- entrada multilinea */
extern const char MSG_PROMPT_READ[];     /* "? "  -- (READ) y (READ-LINE), v1.5 */
extern const char MSG_HASTA_PRONTO[];

/* --- errores de lexer/parser ---
 * MSG_DEMASIADO_ANIDADO es el mensaje del guard de profundidad (la pila
 * hardware del 6502 son 256 bytes; ver parser.h). */
extern const char MSG_ERROR_LEXICO[];
extern const char MSG_LEX_DESBORDAMIENTO[];
extern const char MSG_EXPRESION_INCOMPLETA[];
extern const char MSG_DEMASIADO_ANIDADO[];
/* Guard de REENTRADA del evaluador. Mensaje propio y no el
 * de arriba a proposito -- con el mismo texto para los dos no se
 * podria distinguir "el parser se ha quedado sin niveles" de "el
 * evaluador se ha reentrado demasiadas veces", que son fallos
 * distintos y se arreglan en sitios distintos. */
extern const char MSG_EVAL_DEMASIADO_ANIDADO[];


/* --- evaluador --- */
extern const char MSG_SIMBOLO_NO_LIGADO[];
extern const char MSG_NO_APLICABLE[];
extern const char MSG_ARGUMENTOS_INCORRECTOS[];
extern const char MSG_REQUIERE_ARGUMENTOS[];
extern const char MSG_DIVISION_CERO[];
/* La aritmetica detecta el desbordamiento y lo dice (con racionales el
 * riesgo es alto: sumar dos fracciones multiplica denominadores). */
extern const char MSG_DESBORDAMIENTO[];
extern const char MSG_TIPO_NO_EVALUABLE[];
extern const char MSG_ESPERABA_ENTERO[];
/* 1.5.1 */
extern const char MSG_NOMBRE_NO_SIMBOLO[];
extern const char MSG_FORMA_INCORRECTA[];
/* v1.5 */
extern const char MSG_RANDOM_RANGO[];
extern const char MSG_FIN_ENTRADA[];
extern const char MSG_LOAD_ESPERA_STRING[];
extern const char MSG_REQUIERE_LISTA[];
extern const char MSG_ESPERABA_SIMBOLO[];
/* 1.5.1: celdas, tablas o pila de tareas agotadas; la sesion sigue */
extern const char MSG_SIN_MEMORIA[];
extern const char MSG_STATUS_HEAP[];
extern const char MSG_STATUS_SIMBOLOS[];
extern const char MSG_STATUS_STRINGS[];
extern const char MSG_CLEAN_ANTES[];
extern const char MSG_CLEAN_DESPUES[];

/* Los imprime (STATUS), no el GC: el recolector automatico es mudo y
 * estos dos numeros son la unica forma de ver que ha corrido. */
extern const char MSG_STATUS_GC[];
extern const char MSG_STATUS_GC_ULTIMA[];
/* Picos de profundidad de las cuatro rutas acotadas. Permite calibrar los
 * topes con un numero medido en vez de a ojo, y saber cuanta pila de
 * tareas se usa de la reservada. */
extern const char MSG_STATUS_PICOS[];

/* Textos de (STATUS), (CLEAN) y (NEW). */
extern const char MSG_STATUS_VIVAS[];
extern const char MSG_STATUS_TAREAS[];
extern const char MSG_CLEAN_CELDAS[];
extern const char MSG_NEW_CONFIRMAR[];
extern const char MSG_NEW_REINICIANDO[];
extern const char MSG_NEW_CANCELADO[];

/* --- REPL --- */
extern const char MSG_EXPRESION_LARGA[];

/* --- LOAD ---
 * MSG_LOAD_ANIDADO: aviso del guard de LOAD anidado (ver load.c). */
extern const char MSG_CARGANDO[];
extern const char MSG_FICHERO_NO_ENCONTRADO[];

/* Paginador de help.c y respaldo del banner cuando falta
 * BANNER.INI (inicio.c). */
extern const char MSG_PULSA_TECLA[];
extern const char MSG_BANNER_RESPALDO[];

/* Arranque: dice que REU ha encontrado y, si no hay o es pequena, lo dice
 * y no arranca. */
extern const char MSG_REU_PREFIJO[];
extern const char MSG_REU_KB[];
extern const char MSG_REU_AUSENTE[];
extern const char MSG_REU_PEQUENA[];

/* CPU y TURBO (C64 Ultimate). El arranque la muestra junto a la REU. */
extern const char MSG_CPU_ARRANQUE[];   /* "   CPU: ~" tras la linea de REU */
extern const char MSG_CPU_ESTADO[];     /* "CPU: ~" en (STATUS) */
extern const char MSG_CPU_MHZ[];        /* " MHz" */
extern const char MSG_TURBO_AVISO[];
extern const char MSG_TURBO_OK[];       /* "TURBO: ~" + n + MSG_CPU_MHZ */
extern const char MSG_TURBO_NO[];
extern const char MSG_TURBO_SINEFECTO[];
extern const char MSG_CARGA_COMPLETADA[];
extern const char MSG_LOAD_ANIDADO[];

/* --- v1.5: DIR / SAVE / RESTORE (io.c) --- */
extern const char MSG_IO_ESPERA_NOMBRE[];
extern const char MSG_IO_NOMBRE_INVALIDO[];
extern const char MSG_IO_DISCO[];
extern const char MSG_SAVE_NO_CABE[];
extern const char MSG_RESTORE_SOLO_PROMPT[];
extern const char MSG_IMAGEN_INVALIDA[];
extern const char MSG_IMAGEN_CORRUPTA[];
extern const char MSG_DIR_LIBRES[];
extern const char MSG_IO_GUARDANDO[];
extern const char MSG_IO_RECUPERANDO[];
extern const char MSG_IO_HECHO[];

#endif
