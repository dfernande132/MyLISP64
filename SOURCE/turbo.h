#ifndef TURBO_H
#define TURBO_H

/* =========================================================================
 * MyLISP64 - velocidad de CPU y comando TURBO (Commodore 64 Ultimate)
 * =========================================================================
 * cpu_mhz()
 *   Mide la velocidad de la CPU contando cuantas vueltas da un bucle fijo
 *   en 6 jiffies (~0,1 s; la IRQ del KERNAL cuenta en tiempo real) y la
 *   compara con la cuenta de un C64 a 1 MHz. Devuelve MHz redondeados
 *   (minimo 1). Es una MEDIDA aproximada, no una lectura de registro: en
 *   modo Manual del C64 Ultimate los registros de turbo leen $FF y no hay
 *   otra forma de saberla.
 *
 *   Calibracion: ver BASE_1MHZ en turbo.c (valor derivado de la sonda y de
 *   una medida en el programa; se verifica en maquina). Sin distincion
 *   PAL/NTSC.
 *
 * turbo_activar()
 *   Intenta acelerar la CPU. Devuelve:
 *     TURBO_NO_DISPONIBLE  $D030 y $D031 leen $FF: modo Manual/Off o no es
 *                          un C64 Ultimate; desde el programa no se puede.
 *     TURBO_SIN_EFECTO     habia registros pero la velocidad medida no
 *                          sube de 1 MHz.
 *     TURBO_HECHO          la velocidad medida es de 2 MHz o mas.
 *   Secuencias, las dos medidas en un C64 Ultimate el 17-nov-2026
 *   (con un programa de sonda):
 *     Turbo Enable Bit   $D030 = 1 (usa los ajustes del menu).
 *     Turbo Registers    $D07A = 0, luego $D031 = indice 15 (con bit 7 a
 *                        0: badlines activados; el bit 7 a 1 daria ~6 %
 *                        mas y se descarta a proposito).
 *   No se restaura nada al salir (decision de diseno).
 * ========================================================================= */

#define TURBO_NO_DISPONIBLE 0
#define TURBO_SIN_EFECTO    1
#define TURBO_HECHO         2

unsigned int cpu_mhz(void);
int turbo_activar(void);

#endif
