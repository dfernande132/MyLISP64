#ifndef ENTRADA_MULTILINEA_H
#define ENTRADA_MULTILINEA_H

/* =========================================================================
 * MyLISP64 - Acumulacion de expresiones multilinea
 * =========================================================================
 * C puro sobre dos buffers y una cuenta de parentesis; no toca hardware
 * ni pantalla.
 *
 * El diseno por CALLBACKS es lo que hace que el REPL y LOAD compartan
 * este modulo: el REPL pasa su lector de teclado y su anuncio de prompt,
 * LOAD pasa su lector de fichero y NULL en el anuncio.
 * ========================================================================= */

/* lee una linea "cruda" desde el origen (teclado o fichero) en
   'destino' (hasta 'max' caracteres). Devuelve 1 si hay linea, 0 si
   se acabo la entrada (EOF real). */
typedef int (*LectorLinea)(char *destino, int max);

/* opcional (NULL admitido): atiende las PALABRAS DE COMANDO, las que no
   son expresiones LISP. Solo se consulta cuando el acumulador esta vacio
   -- para que "BYE" a mitad de una
   expresion multilinea se trate como texto normal, no como salida.

   Devuelve:
     0 -- no es un comando; la linea sigue su curso normal
     1 -- es el comando de salida: LeerExpresionCompleta devuelve -1
     2 -- era un comando y YA SE HA ATENDIDO (p.ej. HELP, que imprime);
          se descarta la linea y se vuelve a pedir entrada

   AMPLIADO EN LA 1.1 (antes era un predicado que solo decia si la linea
   era BYE). El codigo 2 existe para que la ACCION del comando viva en
   main.c, donde esta el REPL, y no aqui ni en commands.c: este fichero
   acumula lineas y commands.c compara palabras; ninguno de los dos debe
   imprimir nada. La alternativa -- un predicado con efecto lateral
   dentro -- habria costado cero lineas aqui y habria dejado una funcion
   llamada "es_..." que ademas dibuja una pantalla. */
typedef int (*ComandoDeLinea)(const char *linea);

/* opcional (NULL admitido): se llama antes de cada lectura, indicando
   si se esta continuando una expresion (1) o empezando una nueva (0)
   -- para que el REPL pinte "> " o ".. ". LOAD no necesita anunciar
   nada, pasa NULL. */
typedef void (*AnuncioLectura)(int continuando);

/* opcional (NULL admitido): se llama si una linea (sola, o acumulada)
   supera MAXLEN y se descarta. */
typedef void (*ReportarErrorLongitud)(void);

/* Acumula lineas desde 'leer' hasta que los parentesis balanceen
   (via ContarParentesis), dejando la expresion completa lista para
   parsear (via SetLine + NextToken). Devuelve:
     1  -- hay una expresion completa lista (llamar a NextToken())
     0  -- se acabo la entrada (EOF real)
    -1  -- se pidio salir (solo si 'es_salida' se dispara con el
           acumulador vacio) */
int LeerExpresionCompleta(LectorLinea leer, ComandoDeLinea comando,
                           AnuncioLectura anunciar,
                           ReportarErrorLongitud reportar_error);

#endif