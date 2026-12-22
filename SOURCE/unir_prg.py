#!/usr/bin/env python3
"""Monta mylisp64.prg a partir de las salidas raw del enlazador (v1.5).

El formato prg del enlazador no admite dos memorias de programa, asi que se
enlaza con `--output-format=raw --raw-multiple-memories -o mylisp64.raw`, que
escribe un fichero por memoria. Este script busca `<prefijo>.raw` (memoria `program`, $0801) y
`programHi.raw` ($A000), los une (relleno de ceros en el hueco) y antepone la
direccion de carga $0801.

Uso: python unir_prg.py [prefijo=mylisp64] [salida=mylisp64.prg]
"""
import glob
import os
import sys

LO_BASE, LO_TOPE = 0x0801, 0x9FFF
HI_BASE, HI_TOPE = 0xA000, 0xB4FF

def main():
    pref = sys.argv[1] if len(sys.argv) > 1 else "mylisp64"
    out = sys.argv[2] if len(sys.argv) > 2 else pref + ".prg"
    lo = [pref + ".raw"] if os.path.exists(pref + ".raw") else []
    hi = glob.glob("programHi*.raw")
    if len(lo) != 1 or len(hi) != 1:
        print("unir_prg.py: no identifico los ficheros raw (busco %s.raw y programHi.raw)" % pref)
        return 1
    blo = open(lo[0], "rb").read()
    bhi = open(hi[0], "rb").read()
    if LO_BASE + len(blo) - 1 > LO_TOPE:
        print("unir_prg.py: %s mide %d B y no cabe en $%04x-$%04x" % (lo[0], len(blo), LO_BASE, LO_TOPE))
        return 1
    if HI_BASE + len(bhi) - 1 > HI_TOPE:
        print("unir_prg.py: %s mide %d B y no cabe en $%04x-$%04x" % (hi[0], len(bhi), HI_BASE, HI_TOPE))
        return 1
    imagen = blo + bytes(HI_BASE - LO_BASE - len(blo)) + bhi
    with open(out, "wb") as f:
        f.write(bytes([LO_BASE & 0xFF, LO_BASE >> 8]))
        f.write(imagen)
    print("unir_prg.py: %s = %s (%d B) + %s (%d B), PRG de %d B"
          % (out, lo[0], len(blo), hi[0], len(bhi), len(imagen) + 2))
    return 0

if __name__ == "__main__":
    sys.exit(main())
