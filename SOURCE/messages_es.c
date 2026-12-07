#include "messages.h"

const char *MSG_TITULO        = "  Un interprete LISP para el C64";
const char *MSG_VERSION       = "  Version 1.0 - C64 con REU";
const char *MSG_COPYRIGHT     = "  Desarrollado en 2026 por dfsantos";
const char *MSG_INSTRUCCIONES = "  Escribe una linea y pulsa RETURN.";
const char *MSG_ESCRIBE_BYE   = "  Escribe BYE para salir.";

const char *MSG_PROMPT_REPL     = "> ";
const char *MSG_PROMPT_CONTINUA = ".. ";
const char *MSG_HASTA_PRONTO    = "Hasta pronto.";

const char *MSG_ERROR_LEXICO         = "ERROR LEXICO: ";
const char *MSG_EXPRESION_INCOMPLETA = "Falta )";
const char *MSG_DEMASIADO_ANIDADO    = "Expresion demasiado anidada";
const char *MSG_EVAL_DEMASIADO_ANIDADO = "ERR: EVAL demasiado anidado";


/* --- evaluador --- */
const char *MSG_SIMBOLO_NO_LIGADO        = "ERR: simbolo no ligado: ";
const char *MSG_NO_APLICABLE             = "ERR: no aplicable";
const char *MSG_ARGUMENTOS_INCORRECTOS   = "ERR: argumentos incorrectos";
const char *MSG_REQUIERE_ARGUMENTOS      = "ERR: falta argumento";
const char *MSG_DIVISION_CERO            = "ERR: division por cero";
const char *MSG_DESBORDAMIENTO           = "ERR: desbordamiento";
const char *MSG_TIPO_NO_EVALUABLE        = "ERR: tipo no evaluable";
const char *MSG_ESPERABA_ENTERO          = "ERR: se esperaba entero";
const char *MSG_LOAD_ESPERA_STRING       = "ERR: LOAD necesita nombre";
const char *MSG_REQUIERE_LISTA           = "ERR: se esperaba lista";
const char *MSG_ESPERABA_SIMBOLO         = "ERR: se esperaba simbolo/txt";
const char *MSG_HEAP_AGOTADO             = "* HEAP AGOTADO *";
const char *MSG_STATUS_HEAP              = "Heap: ";
const char *MSG_STATUS_SIMBOLOS          = "Simbolos: ";
const char *MSG_STATUS_STRINGS           = "Textos: ";
const char *MSG_CLEAN_ANTES              = "GC antes: ";
const char *MSG_CLEAN_DESPUES            = "GC despues: ";
const char *MSG_STATUS_GC            = "GC: ";
const char *MSG_STATUS_GC_ULTIMA     = " veces, ultima libero ";
const char *MSG_STATUS_PICOS         = "picos: parser ";
const char *MSG_STATUS_VIVAS  = "%, vivas ";
const char *MSG_STATUS_TAREAS = " tareas ";
const char *MSG_CLEAN_CELDAS  = " celdas (";
const char *MSG_NEW_CONFIRMAR            = "Borrar todo? (s/n): ";
const char *MSG_NEW_REINICIANDO          = "Reiniciando";
const char *MSG_NEW_CANCELADO            = "Cancelado.";

/* --- REPL --- */
const char *MSG_EXPRESION_LARGA = "ERR: expresion demasiado larga";

/* --- LOAD --- */
const char *MSG_CARGANDO            = "Cargando ";
const char *MSG_FICHERO_NO_ENCONTRADO = "ERR: fichero no encontrado: ";
const char *MSG_PULSA_TECLA   = "-- pulsa una tecla --";
const char *MSG_BANNER_RESPALDO = "  M Y L I S P 6 4";
const char *MSG_REU_PREFIJO = "  REU: ";
const char *MSG_REU_KB      = " KB";
const char *MSG_REU_AUSENTE = "MYLISP64 NECESITA UNA REU (512 KB)";
const char *MSG_CPU_ARRANQUE = "   CPU: ";
const char *MSG_CPU_ESTADO   = "CPU: ";
const char *MSG_CPU_MHZ      = " MHz";
const char *MSG_TURBO_AVISO  = "  TURBO: acelera en un C64 Ultimate";
const char *MSG_TURBO_OK     = "TURBO: ";
const char *MSG_TURBO_NO     = "TURBO: NO DISPONIBLE (MODO MANUAL?)";
const char *MSG_TURBO_SINEFECTO = "TURBO: LA VELOCIDAD NO CAMBIA";
const char *MSG_REU_PEQUENA = "REU PEQUENA: HACEN FALTA 512 KB";
const char *MSG_CARGA_COMPLETADA    = "Carga completada.";
const char *MSG_LOAD_ANIDADO        = "ERR: LOAD anidado";
