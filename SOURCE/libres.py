#!/usr/bin/env python3
"""Bytes libres de la ventana `program` segun ln6502.lst (lo llama el Makefile).

El % del .lst esta redondeado y no sirve (1 % son ~390 B). Aqui se calcula
exacto: direccion final de `program` menos el final de la ultima seccion
colocada (la fila `> program-nobits`, que es la ultima de la ventana).
Referencia: la 1.1 dejaba 2149 B libres (medido el 8 dic 2026).
Uso: python libres.py [ln6502.lst]
"""
import re
import sys

BASE_1_1 = 2149

def main():
    ruta = sys.argv[1] if len(sys.argv) > 1 else "ln6502.lst"
    texto = open(ruta, encoding="latin-1").read()
    m = re.search(r"^program\s+([0-9a-f]{4})-([0-9a-f]{4})\s+([0-9a-f]+)\s+([\d.]+)%", texto, re.M)
    if not m:
        print("libres.py: no encuentro la fila 'program' en", ruta)
        return 1
    fin = int(m.group(2), 16)
    ultimo = 0
    for s in re.finditer(r"^\s+> program(?!Hi)[\w-]*\s+([0-9a-f]{4})-([0-9a-f]{4})", texto, re.M):
        ultimo = max(ultimo, int(s.group(2), 16))
    if not ultimo:
        print("libres.py: no encuentro las filas '> program-*' en", ruta)
        return 1
    libres = fin - ultimo
    print("Ventana program: %s%% usada, %d bytes libres (final de uso $%04x, techo $%04x)"
          % (m.group(4), libres, ultimo, fin))
    print("  respecto a la 1.1 (%d libres): %+d bytes" % (BASE_1_1, libres - BASE_1_1))
    hult = 0
    for h in re.finditer(r"^\S+\s+([0-9a-f]{4})-([0-9a-f]{4})\s+[0-9a-f]+\s+programHi", texto, re.M):
        hult = max(hult, int(h.group(2), 16))
    if hult:
        print("Ventana programHi (code_io): final de uso $%04x, techo $b4ff, %d bytes libres" % (hult, 0xb4ff - hult))
    return 0

if __name__ == "__main__":
    sys.exit(main())
