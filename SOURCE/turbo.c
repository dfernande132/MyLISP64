#include "turbo.h"

#pragma require __preserve_zp

#define D030        (*(volatile unsigned char *)0xD030)
#define D031        (*(volatile unsigned char *)0xD031)
#define D07A        (*(volatile unsigned char *)0xD07A)
#define D07B        (*(volatile unsigned char *)0xD07B)
#define JIFFY_BAJO  (*(volatile unsigned char *)0x00A2)

/* Vueltas de ESTE bucle a 1 MHz en 6 jiffies. Valor DERIVADO, no medido
 * directamente: un programa de sonda (otro bucle) dio 1011 a 1 MHz y
 * x63.7 a 64 MHz; este bucle, en el programa, dio "73" donde debia salir
 * 64, o sea que da ~14 % mas vueltas que el de la sonda. 1011 * 73 / 63.7
 * = 1159. Se verifica en maquina: a 1 MHz debe salir 1 y a 64 MHz, 64.
 * Sin distincion PAL/NTSC: la estimacion que habia para NTSC partia de un
 * jiffy a 50 Hz que no esta comprobado. */
#define BASE_1MHZ 1159UL

static unsigned long vueltas(void) {
    unsigned char t;
    unsigned long n = 0;

    t = JIFFY_BAJO;
    while (JIFFY_BAJO == t) { }
    t = JIFFY_BAJO;
    while ((unsigned char)(JIFFY_BAJO - t) < 6) {
        n++;
    }
    return n;
}

unsigned int cpu_mhz(void) {
    unsigned long base = BASE_1MHZ;
    unsigned long mhz = (vueltas() + base / 2UL) / base;

    if (mhz < 1UL) mhz = 1UL;
    if (mhz > 99UL) mhz = 99UL;
    return (unsigned int)mhz;
}

int turbo_activar(void) {
    unsigned char d030 = D030;
    unsigned char d031 = D031;

    if (d030 == 0xFF && d031 == 0xFF) {
        return TURBO_NO_DISPONIBLE;
    }

    if (d030 != 0xFF) {
        /* Turbo Enable Bit: bit 0 = 1 -> usar los ajustes del menu. */
        D030 = 1;
        if (cpu_mhz() >= 2) return TURBO_HECHO;
        /* Respaldo: indice 15 (maximo del modelo). */
        D031 = (unsigned char)((d031 & 0x70) | 15);
        if (cpu_mhz() >= 2) return TURBO_HECHO;
        return TURBO_SIN_EFECTO;
    }

    /* Turbo Registers: $D031 solo actua tras escribir $D07A. */
    D07A = 0;
    D031 = (unsigned char)((d031 & 0x70) | 15);
    if (cpu_mhz() >= 2) return TURBO_HECHO;
    /* Respaldo: $D07B ("Turbo" SuperCPU). Sin medir en frio: la sonda solo
     * lo probo con el turbo ya activo. */
    D07B = 0;
    if (cpu_mhz() >= 2) return TURBO_HECHO;
    return TURBO_SIN_EFECTO;
}
