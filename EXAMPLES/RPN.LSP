; Calculadora en notacion polaca inversa (RPN) para MyLISP 1.5.
; Usa READ-LINE (1.5): se escribe la linea tal cual, sin parentesis ni comillas.
;
;   (LOAD "RPN.LSP")
;   (CALC)
;   ? 6 7 + 2 * 6 - 5 /
;   4
;   ? 1 3 /
;   1/3
;   ?            <- linea vacia: termina
;
; Tambien se puede usar sin teclado: (RPN '(6 7 + 2 * 6 - 5 /))
; Sin decimales: 5.0 se lee como dos numeros (5 0). La division es exacta
; (racionales). Errores devueltos como simbolo: FALTAN-DATOS, SOBRAN-DATOS,
; DIV-POR-CERO, TOKEN-RARO.

(DEFUN CADR (X) (CAR (CDR X)))
(DEFUN CDDR (X) (CDR (CDR X)))

(DEFUN OPERADOR? (T1)
  (COND ((EQ T1 '+) T) ((EQ T1 '-) T) ((EQ T1 '*) T) ((EQ T1 '/) T) (T NIL)))

; A es el penultimo dato apilado y B el ultimo: A op B
(DEFUN OPERAR (OP A B)
  (COND ((EQ OP '+) (+ A B))
        ((EQ OP '-) (- A B))
        ((EQ OP '*) (* A B))
        (T (/ A B))))

(DEFUN RPNP (TKS PILA)
  (COND ((NULL TKS)
         (IF (NULL (CDR PILA)) (IF (NULL PILA) 'FALTAN-DATOS (CAR PILA)) 'SOBRAN-DATOS))
        ((NUMBERP (CAR TKS))
         (RPNP (CDR TKS) (CONS (CAR TKS) PILA)))
        ((NOT (OPERADOR? (CAR TKS))) 'TOKEN-RARO)
        ((NULL (CDR PILA)) 'FALTAN-DATOS)
        ((AND (EQ (CAR TKS) '/) (EQUAL (CAR PILA) 0)) 'DIV-POR-CERO)
        (T (RPNP (CDR TKS)
                 (CONS (OPERAR (CAR TKS) (CADR PILA) (CAR PILA)) (CDDR PILA))))))

(DEFUN RPN (TKS) (RPNP TKS NIL))

(DEFUN BUCLE ()
  (LET ((L (READ-LINE)))
    (IF (NULL L)
        'FIN
        (PROGN (PRINT (RPN L)) (BUCLE)))))

(DEFUN CALC ()
  (PRINT "RPN (linea vacia = salir)")
  (BUCLE))
