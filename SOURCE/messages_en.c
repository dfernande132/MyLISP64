#include "messages.h"

/* Pantalla de 40 columnas: un mensaje de error cabe en una linea si, con su
 * prefijo y su dato, no pasa de 39 caracteres. Por eso algunos textos son mas
 * cortos que en los otros ports de MyLISP. */

const char MSG_TITULO[]        = "  A LISP interpreter for the C64";
const char MSG_VERSION[]       = "  Version 1.5.2 - C64 with REU";
const char MSG_COPYRIGHT[]     = "  Developed in 2026 by dfsantos";
const char MSG_INSTRUCCIONES[] = "  Type a line and press RETURN.";
const char MSG_ESCRIBE_BYE[]   = "  Type BYE to exit.";

const char MSG_PROMPT_REPL[]     = "> ";
const char MSG_PROMPT_CONTINUA[] = ".. ";
const char MSG_PROMPT_READ[]     = "? ";
const char MSG_HASTA_PRONTO[]    = "Goodbye.";

const char MSG_ERROR_LEXICO[]         = "LEX ERR: ";
const char MSG_LEX_DESBORDAMIENTO[]   = "overflow";
const char MSG_EXPRESION_INCOMPLETA[] = "Expected )";
const char MSG_DEMASIADO_ANIDADO[]    = "Expression too deeply nested";
const char MSG_EVAL_DEMASIADO_ANIDADO[] = "ERR: EVAL nested too deeply";


/* --- evaluador --- */
const char MSG_SIMBOLO_NO_LIGADO[]        = "ERR: unbound: ";
const char MSG_NO_APLICABLE[]             = "ERR: not applicable";
const char MSG_ARGUMENTOS_INCORRECTOS[]   = "ERR: wrong args";
const char MSG_REQUIERE_ARGUMENTOS[]      = "ERR: missing argument";
const char MSG_DIVISION_CERO[]            = "ERR: division by zero";
const char MSG_DESBORDAMIENTO[]           = "ERR: overflow";
const char MSG_TIPO_NO_EVALUABLE[]        = "ERR: type not evaluable";
const char MSG_ESPERABA_ENTERO[]          = "ERR: expected integer";
const char MSG_LOAD_ESPERA_STRING[]       = "ERR: LOAD needs name";
const char MSG_REQUIERE_LISTA[]           = "ERR: expected list";
const char MSG_ESPERABA_SIMBOLO[]         = "ERR: expected symbol/str";
const char MSG_SIN_MEMORIA[]              = "ERR: out of memory";
const char MSG_STATUS_HEAP[]              = "Heap: ";
const char MSG_STATUS_SIMBOLOS[]          = "Symbols: ";
const char MSG_STATUS_STRINGS[]           = "Strings: ";
const char MSG_CLEAN_ANTES[]              = "GC before: ";
const char MSG_CLEAN_DESPUES[]            = "GC after: ";
const char MSG_STATUS_GC[]            = "GC: ";
const char MSG_STATUS_GC_ULTIMA[]     = " runs, last freed ";
const char MSG_STATUS_PICOS[]         = "peaks: parser ";
const char MSG_STATUS_VIVAS[]  = "%, live ";
const char MSG_STATUS_TAREAS[] = " tasks ";
const char MSG_CLEAN_CELDAS[]  = " cells (";
const char MSG_NEW_CONFIRMAR[]            = "Erase everything? (y/n): ";
const char MSG_NEW_REINICIANDO[]          = "Resetting";
const char MSG_NEW_CANCELADO[]            = "Cancelled.";

/* --- REPL --- */
const char MSG_RANDOM_RANGO[] = "ERR: RANDOM needs an integer > 0";
const char MSG_FIN_ENTRADA[] = "ERR: end of input";
const char MSG_EXPRESION_LARGA[] = "ERR: expression too long";

/* --- 1.5.1 --- */
const char MSG_NOMBRE_NO_SIMBOLO[] = "ERR: expected symbol";
const char MSG_FORMA_INCORRECTA[]  = "ERR: malformed form";

/* --- LOAD --- */
const char MSG_CARGANDO[]            = "Loading ";
const char MSG_FICHERO_NO_ENCONTRADO[] = "ERR: file not found: ";
const char MSG_PULSA_TECLA[]   = "-- press any key --";
const char MSG_BANNER_RESPALDO[] = "  M Y L I S P 6 4";
const char MSG_REU_PREFIJO[] = "  REU: ";
const char MSG_REU_KB[]      = " KB";
const char MSG_REU_AUSENTE[] = "MYLISP64 NEEDS A REU (512 KB)";
const char MSG_CPU_ARRANQUE[] = "   CPU: ";
const char MSG_CPU_ESTADO[]   = "CPU: ";
const char MSG_CPU_MHZ[]      = " MHz";
const char MSG_TURBO_AVISO[]  = "  TURBO: speed up on a C64 Ultimate";
const char MSG_TURBO_OK[]     = "TURBO: ";
const char MSG_TURBO_NO[]     = "TURBO: NOT AVAILABLE (MANUAL MODE?)";
const char MSG_TURBO_SINEFECTO[] = "TURBO: NO SPEED CHANGE";
const char MSG_REU_PEQUENA[] = "REU TOO SMALL: 512 KB NEEDED";
const char MSG_CARGA_COMPLETADA[]    = "Load complete.";
const char MSG_LOAD_ANIDADO[]        = "ERR: nested LOAD";

/* --- v1.5: DIR / SAVE / RESTORE --- */
const char MSG_IO_ESPERA_NOMBRE[]     = "ERR: file name (string) expected";
const char MSG_IO_NOMBRE_INVALIDO[]   = "ERR: invalid file name";
const char MSG_IO_DISCO[]             = "ERR: disk error";
const char MSG_SAVE_NO_CABE[]         = "ERR: not enough disk space";
const char MSG_RESTORE_SOLO_PROMPT[]  = "ERR: RESTORE only works at the prompt";
const char MSG_IMAGEN_INVALIDA[]      = "ERR: not a valid image";
const char MSG_IMAGEN_CORRUPTA[]      = "ERR: corrupt image; memory reset";
const char MSG_DIR_LIBRES[]           = " blocks free";
const char MSG_IO_GUARDANDO[]         = "Saving ";
const char MSG_IO_RECUPERANDO[]       = "Restoring ";
const char MSG_IO_HECHO[]             = "Done.";
