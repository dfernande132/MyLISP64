;;; =========================================================================
;;; MyLISP64 - reu_celda.s : transferencia de UNA celda con la REU
;;; =========================================================================
;;; Las dos rutas calientes del interprete. Declaradas en reu.h:
;;;
;;;     void reu_celda_fetch(unsigned int idx);   /* REU -> reu_celda */
;;;     void reu_celda_stash(unsigned int idx);   /* reu_celda -> REU */
;;;
;;; Van en ensamblador aparte y no en __asm dentro de C por una medida, no
;;; por gusto (medido desensamblando la salida de una sonda): con -O2 el
;;; optimizador aplica "cross call" tambien al ensamblador en linea y
;;; convirtio los tres desplazamientos en tres JSR. Un .s no pasa por el
;;; optimizador.
;;;
;;; ENTRADA: idx en _Zp+0 (bajo) y _Zp+1 (alto). Es donde Calypsi pasa el
;;; primer parametro de 16 bits (guia, "Calling convention"), y es lo que
;;; se ve en el codigo que genera Calypsi para una funcion equivalente en C.
;;;
;;; DESTRUYE: A, X, _Zp+0.._Zp+2. Todo ello es de libre uso para la funcion
;;; llamada segun la misma convencion (X, Y y _Zp 0-23 se destruyen).
;;;
;;; DA POR HECHO lo que deja reu_init(): direccion C64 = reu_celda,
;;; longitud = 8, control = 0. Con AUTOLOAD (ordenes $B0/$B1) esos
;;; registros vuelven a su valor tras cada transferencia, asi que aqui solo
;;; se escriben la direccion REU y la orden.
;;;
;;; DIRECCION REU = idx * 8, 19 bits: el heap empieza en 0 y ocupa los
;;; bancos 0-3 enteros (reu.h), asi que no hay base que sumar. Tres
;;; desplazamientos de 24 bits sobre (A, _Zp+1, _Zp+2).
;;;
;;; Ciclos del fetch (6502, sin contar el JSR de quien llama):
;;;     ldx 2, banco a cero 2+3, cargar bajo 3,
;;;     3 x (asl a 2 + rol zp 5 + rol zp 5) = 36,
;;;     tres registros 4 + 3+4 + 3+4 = 18, orden 4, DMA 8, rts 6  = 82
;;; El stash son 3 mas (el salto). El fetch es el frecuente y cae recto.
;;;
;;; TODO EN UNA SOLA SECCION, a proposito: el salto corto de stash a la
;;; parte comun exige que el enlazador no separe los tres trozos.
;;; =========================================================================

              .extern _Zp

              .section code
              .public reu_celda_stash
              .public reu_celda_fetch
reu_celda_stash:
              ldx     #0xb0         ; stash con autoload
              bne     reu_celda_comun ; siempre salta (X no es cero)
reu_celda_fetch:
              ldx     #0xb1         ; fetch con autoload
reu_celda_comun:
              lda     #0
              sta     zp:_Zp+2      ; banco
              lda     zp:_Zp+0      ; byte bajo de idx
              asl     a
              rol     zp:_Zp+1
              rol     zp:_Zp+2
              asl     a
              rol     zp:_Zp+1
              rol     zp:_Zp+2
              asl     a
              rol     zp:_Zp+1
              rol     zp:_Zp+2
              sta     0xdf04
              lda     zp:_Zp+1
              sta     0xdf05
              lda     zp:_Zp+2
              sta     0xdf06
              stx     0xdf01        ; la CPU se para durante la copia
              rts
