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

#endif
