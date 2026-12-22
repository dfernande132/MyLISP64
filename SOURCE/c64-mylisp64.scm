;;; c64-mylisp64.scm -- modelo de memoria de MyLISP64
;;;
;;; Punto de partida: c64-plain.scm de fabrica (calypsi-6502/linker-rules).
;;; Cambios respecto a el:
;;;
;;;   1. upperdata ($C000-$CFFF) solo para cstack. De fabrica comparte la zona
;;;      con zdata y heap y, con el cstack de 4096 B, zdata ya no cabe.
;;;   2. zdata no se nombra: cae en "program".
;;;   3. (block cstack (size #x1000)): 4096 bytes.
;;;
;;; symtab EN $A000-$BFFF, Y POR QUE NO APARECE AQUI:
;;;
;;;   $A000-$BFFF (8192 B, RAM bajo la ROM BASIC) NO se declara al enlazador.
;;;   Se usa desde C por direccion fija (SYMTAB_RAM_BASE, reu.h), con la
;;;   ROM BASIC desconectada ($01 = $36) desde el principio de main() y
;;;   reconectada ($37) justo antes de volver.
;;;
;;;   No se ponen ahi ni cstack ni zdata A PROPOSITO. Leido en el SDK de C64
;;;   (stub_exit.s, exit.c): DESPUES de que main() devuelva, exit() cierra
;;;   los streams y _Stub_exit lee _InitialStack, todo ello variables de
;;;   zdata y usando el cstack. Si estuvieran bajo la ROM, habria que
;;;   reconectar BASIC despues de ese codigo, o sea sustituir _Stub_exit por
;;;   una copia en ensamblador. Con cstack y zdata fuera de $A000-$BFFF
;;;   basta con restaurar $01 al final de main().
;;;
;;; El nombre empieza por "c64-" porque el enlazador elige la biblioteca del
;;; C64 por ese prefijo (target-specific, "Board support").

(define memories
  '((memory program
            (address (#x801 . #x9fff)) (type any)
            (section (programStart #x801) (startup #x80e)))
    ;; v1.5: codigo del modulo IO (code_io, cdata_io), en una memoria aparte
    ;; con su propio fichero de salida (--raw-multiple-memories); el PRG se
    ;; monta con tools/unir_prg.py. Mapa de $A000-$BFFF en ram_alta.h.
    ;; Solo corre con $01=$36 (ROM de BASIC fuera).
    (memory programHi
            (address (#xa000 . #xb4ff)) (type any)
            (section code_io cdata_io))
    (memory zeroPage (address (#x2 . #xff)) (type ram) (qualifier zpage))
    (memory stackPage (address (#x100 . #x1ff)) (type ram))
    (memory freeSpace (address (#x02a7 . #x02ff)) (section zpsave))
    (memory upperdata
            (address (#xc000 . #xcfff))
            (section cstack))
    (block cstack (size #x1000))
    ))
