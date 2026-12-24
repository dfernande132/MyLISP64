#include "messages.h"

/* Pantalla de 40 columnas: un mensaje de error cabe en una linea si, con su
 * prefijo y su dato, no pasa de 39 caracteres. Por eso algunos textos son mas
 * cortos que en los otros ports de MyLISP. */

const char MSG_TITULO[]        = "  Un interprete LISP para el C64";
const char MSG_VERSION[]       = "  Version 1.5.2 - C64 con REU";
const char MSG_COPYRIGHT[]     = "  Desarrollado en 2026 por dfsantos";
const char MSG_INSTRUCCIONES[] = "  Escribe una linea y pulsa RETURN.";
const char MSG_ESCRIBE_BYE[]   = "  Escribe BYE para salir.";

const char MSG_PROMPT_REPL[]     = "> ";
const char MSG_PROMPT_CONTINUA[] = ".. ";
const char MSG_PROMPT_READ[]     = "? ";
const char MSG_HASTA_PRONTO[]    = "Hasta pronto.";

const char MSG_ERROR_LEXICO[]         = "ERROR LEXICO: ";
const char MSG_LEX_DESBORDAMIENTO[]   = "DESBORDAMIENTO";
const char MSG_EXPRESION_INCOMPLETA[] = "Falta )";
const char MSG_DEMASIADO_ANIDADO[]    = "Expresion demasiado anidada";
const char MSG_EVAL_DEMASIADO_ANIDADO[] = "ERR: EVAL demasiado anidado";


/* --- evaluador --- */
const char MSG_SIMBOLO_NO_LIGADO[]        = "ERR: simbolo no ligado: ";
const char MSG_NO_APLICABLE[]             = "ERR: no aplicable";
const char MSG_ARGUMENTOS_INCORRECTOS[]   = "ERR: argumentos incorrectos";
const char MSG_REQUIERE_ARGUMENTOS[]      = "ERR: falta argumento";
const char MSG_DIVISION_CERO[]            = "ERR: division por cero";
const char MSG_DESBORDAMIENTO[]           = "ERR: desbordamiento";
const char MSG_TIPO_NO_EVALUABLE[]        = "ERR: tipo no evaluable";
const char MSG_ESPERABA_ENTERO[]          = "ERR: se esperaba entero";
const char MSG_LOAD_ESPERA_STRING[]       = "ERR: LOAD necesita nombre";
const char MSG_REQUIERE_LISTA[]           = "ERR: se esperaba lista";
const char MSG_ESPERABA_SIMBOLO[]         = "ERR: se esperaba simbolo/txt";
const char MSG_SIN_MEMORIA[]              = "ERR: memoria agotada";
const char MSG_STATUS_HEAP[]              = "Heap: ";
const char MSG_STATUS_SIMBOLOS[]          = "Simbolos: ";
const char MSG_STATUS_STRINGS[]           = "Textos: ";
const char MSG_CLEAN_ANTES[]              = "GC antes: ";
const char MSG_CLEAN_DESPUES[]            = "GC despues: ";
const char MSG_STATUS_GC[]            = "GC: ";
const char MSG_STATUS_GC_ULTIMA[]     = " veces, ultima libero ";
const char MSG_STATUS_PICOS[]         = "picos: parser ";
const char MSG_STATUS_VIVAS[]  = "%, vivas ";
const char MSG_STATUS_TAREAS[] = " tareas ";
const char MSG_CLEAN_CELDAS[]  = " celdas (";
const char MSG_NEW_CONFIRMAR[]            = "Borrar todo? (s/n): ";
const char MSG_NEW_REINICIANDO[]          = "Reiniciando";
const char MSG_NEW_CANCELADO[]            = "Cancelado.";

/* --- REPL --- */
const char MSG_RANDOM_RANGO[] = "ERR: RANDOM necesita un entero > 0";
const char MSG_FIN_ENTRADA[] = "ERR: fin de la entrada";
const char MSG_EXPRESION_LARGA[] = "ERR: expresion demasiado larga";

/* --- 1.5.1 --- */
const char MSG_NOMBRE_NO_SIMBOLO[] = "ERR: se esperaba simbolo";
const char MSG_FORMA_INCORRECTA[]  = "ERR: forma incorrecta";

/* --- LOAD --- */
const char MSG_CARGANDO[]            = "Cargando ";
const char MSG_FICHERO_NO_ENCONTRADO[] = "ERR: no encontrado: ";
const char MSG_PULSA_TECLA[]   = "-- pulsa una tecla --";
const char MSG_BANNER_RESPALDO[] = "  M Y L I S P 6 4";
const char MSG_REU_PREFIJO[] = "  REU: ";
const char MSG_REU_KB[]      = " KB";
const char MSG_REU_AUSENTE[] = "MYLISP64 NECESITA UNA REU (512 KB)";
const char MSG_CPU_ARRANQUE[] = "   CPU: ";
const char MSG_CPU_ESTADO[]   = "CPU: ";
const char MSG_CPU_MHZ[]      = " MHz";
const char MSG_TURBO_AVISO[]  = "  TURBO: acelera en un C64 Ultimate";
const char MSG_TURBO_OK[]     = "TURBO: ";
const char MSG_TURBO_NO[]     = "TURBO: NO DISPONIBLE (MODO MANUAL?)";
const char MSG_TURBO_SINEFECTO[] = "TURBO: LA VELOCIDAD NO CAMBIA";
const char MSG_REU_PEQUENA[] = "REU PEQUENA: HACEN FALTA 512 KB";
const char MSG_CARGA_COMPLETADA[]    = "Carga completada.";
const char MSG_LOAD_ANIDADO[]        = "ERR: LOAD anidado";

/* --- v1.5: DIR / SAVE / RESTORE --- */
const char MSG_IO_ESPERA_NOMBRE[]     = "ERR: se esperaba nombre de fichero";
const char MSG_IO_NOMBRE_INVALIDO[]   = "ERR: nombre de fichero no valido";
const char MSG_IO_DISCO[]             = "ERR: error de disco";
const char MSG_SAVE_NO_CABE[]         = "ERR: no hay espacio en el disco";
const char MSG_RESTORE_SOLO_PROMPT[]  = "ERR: RESTORE solo en el prompt";
const char MSG_IMAGEN_INVALIDA[]      = "ERR: no es una imagen valida";
const char MSG_IMAGEN_CORRUPTA[]      = "ERR: imagen corrupta; memoria borrada";
const char MSG_DIR_LIBRES[]           = " bloques libres";
const char MSG_IO_GUARDANDO[]         = "Guardando ";
const char MSG_IO_RECUPERANDO[]       = "Recuperando ";
const char MSG_IO_HECHO[]             = "Hecho.";
