#ifndef FILEIO_H
#define FILEIO_H

/* =========================================================================
 * MyLISP64 - Lectura de ficheros por KERNAL
 * =========================================================================
 * Se habla con las rutinas de fichero del KERNAL por direccion fija, misma
 * tecnica que input.c usa para GETIN ($FFE4). No se usa fopen()/fgets():
 *
 *   1. SIN BUFFER DE LECTURA. CHRIN devuelve UN byte, asi que no hace
 *      falta un buffer de bloque. En un C64 cada byte de RAM cuenta.
 *   2. SIN STDIO. Arrastrar stdio para leer un fichero cuesta kilobytes
 *      de programa que aqui no hay.
 *   3. SETNAM y SETLFS pasan sus argumentos en los registros A/X/Y, y eso
 *      no se puede hacer con un puntero a funcion desde C. Se usan las
 *      envolturas __set_filename, __set_logical_file y __chkin de las
 *      bibliotecas de Calypsi para C64, declaradas en fileio.c con su
 *      misma firma.
 *
 * UN SOLO FICHERO ABIERTO A LA VEZ, y basta para (LOAD "..."), que no es
 * recursivo.
 *
 * EL CANAL DE ENTRADA SOLO ESTA ACTIVO MIENTRAS SE LEE UNA LINEA, y se
 * suelta entre linea y linea. Motivo: CHKIN redirige la ENTRADA, y GETIN
 * ($FFE4, el de input.c para el teclado) lee del canal de entrada activo
 * igual que CHRIN. Si el fichero se quedara como canal, cualquier lectura
 * de teclado entre lineas leeria del fichero. La salida a pantalla no se
 * ve afectada (CHKIN no toca el canal de SALIDA), asi que imprimir
 * resultados entre lineas es seguro.
 * ========================================================================= */

/* Numero de dispositivo del disco: la unidad 8 (una 1541 real o la
 * emulada por un C64 Ultimate o VICE). */
#define FICHERO_DISPOSITIVO_DISCO  8

/* Abre 'nombre' para lectura en 'dispositivo'. Devuelve 1 si se abrio
 * bien, 0 si no (fichero inexistente, dispositivo ausente, etc.).
 *
 * 'nombre' se manda al DOS TAL CUAL, byte a byte, sin traducir: los
 * nombres del directorio son PETSCII, y para las letras mayusculas
 * PETSCII y ASCII coinciden numericamente ($41-$5A). O sea que un
 * literal ASCII en mayusculas ya es el nombre correcto. Convertir a
 * mayusculas lo que venga del usuario NO se hace aqui -- es politica de
 * quien llama (load.c), no del mecanismo. */
int fichero_abrir(const char *nombre, unsigned char dispositivo);

/* Lee una linea (sin el terminador) en 'destino', hasta 'max'
 * caracteres. Devuelve 1 si hay linea, 0 si se acabo la entrada.
 * Firma compatible con LectorLinea (entrada_multilinea.h), que es
 * exactamente para lo que existe.
 *
 * Acepta los TRES terminadores posibles sin distinguir procedencia:
 * LF (10, ficheros creados en PC/Unix -- CAS.LSP es asi, medido),
 * CR (13, convenio Commodore) y CR+LF. No se da por hecho ninguno. */
int fichero_leer_linea(char *destino, int max);

/* Cierra el fichero abierto. Seguro de llamar aunque no haya ninguno. */
void fichero_cerrar(void);

/* ---- v1.5: ficheros binarios, directorio y escritura (io.c) ---- */

/* Como fichero_abrir() pero con la direccion secundaria a elegir: 2 es un
 * fichero de datos; 0 con el nombre "$" lee el directorio. */
int fichero_abrir_sec(const char *nombre, unsigned char dispositivo,
                      unsigned char secundaria);

/* Para leer otro fichero (el directorio, una imagen) mientras un LOAD tiene
 * el suyo abierto. Siempre por pares: apilar (cierra el del LOAD), abrir y
 * leer, desapilar (cierra el segundo, reabre el del LOAD y salta lo ya
 * leido). Solo se puede llamar entre dos lineas del LOAD. */
void fichero_apilar(void);
int fichero_desapilar(void);    /* 0: no se pudo reabrir el del LOAD */

/* Lee hasta 'n' bytes SIN interpretar nada (a diferencia de
 * fichero_leer_linea). Devuelve cuantos entrego; menos de 'n' = fin de
 * fichero o error. Un solo CHKIN/CLRCHN por llamada. */
unsigned int fichero_leer_bloque(unsigned char *destino, unsigned int n);

/* Abre para ESCRIBIR. 'nombre_dos' va tal cual al DOS, o sea con el
 * prefijo y el sufijo ya puestos: "@0:NOMBRE,S,W" (sustituye si existe).
 * Fichero logico aparte (3), asi que puede coexistir con uno de lectura. */
int fichero_escribir_abrir(const char *nombre_dos);

/* Escribe 'n' bytes. Devuelve 1 si el bus no dio error. */
int fichero_escribir(const unsigned char *origen, unsigned int n);

/* Cierra el fichero de escritura y lee el canal de errores del DOS.
 * Devuelve 1 si el DOS dice OK (codigo < 20), 0 si no. Es la UNICA forma
 * de enterarse de disco lleno, disco protegido, etc. */
int fichero_escribir_cerrar(void);

/* Cierra el canal de errores, abierto desde el primer SAVE. Llamar al salir,
 * con BASIC aun desconectado (el codigo esta en $A000+). */
void fichero_fin(void);

#endif
