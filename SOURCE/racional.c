#include "racional.h"

/* =========================================================================
 * Ver racional.h para el modelo y el porque.
 *
 * REGLA DE LA CASA QUE SE APLICA AQUI (ninguna
 * expresion combina DOS valores calculados en aritmetica de 32 bits. Cada
 * producto y cada suma van a una local antes de usarse. No es estilo: con
 * ciertas formas de expresion cc6502 devuelve el resultado con los dos
 * bytes bajos intercambiados, y este fichero es aritmetica de 32 bits de
 * principio a fin -- es el sitio del proyecto donde mas caro saldria.
 * ========================================================================= */

/* Umbral del camino rapido de la multiplicacion: 46340^2 = 2 147 395 600,
 * que cabe en 31 bits. Si los dos operandos estan por debajo, el producto
 * cabe SEGURO y nos ahorramos una division de 32 bits, que en el 6502 son
 * cientos de ciclos y aqui se ejecutaria en cada operacion. */
#define RAIZ_MAXLONG 46340L

static long valor_absoluto(long v) {
    return (v < 0) ? -v : v;
}

/* Euclides iterativo. Iterativo y no recursivo por la misma razon que el
 * marcado del GC: la pila hardware del 6502 son 256 bytes. Devuelve siempre >= 0. */
static long mcd(long a, long b) {
    long t;

    a = valor_absoluto(a);
    b = valor_absoluto(b);
    while (b != 0) {
        t = a % b;
        a = b;
        b = t;
    }
    return a;
}

int entero_sumar(long a, long b, long *r) {
    long limite;

    if (b > 0) {
        limite = RACIONAL_MAXLONG - b;
        if (a > limite) return 0;
    } else if (b < 0) {
        limite = -RACIONAL_MAXLONG - b;
        if (a < limite) return 0;
    }
    *r = a + b;
    return 1;
}

int entero_restar(long a, long b, long *r) {
    /* -MAXLONG cabe, luego negar b es seguro para todo b que haya pasado
     * por el lexer o por una operacion comprobada. */
    long nb = -b;
    return entero_sumar(a, nb, r);
}

int entero_multiplicar(long a, long b, long *r) {
    long aa, bb, limite;

    if (a == 0 || b == 0) {
        *r = 0;
        return 1;
    }

    aa = valor_absoluto(a);
    bb = valor_absoluto(b);

    if (aa < RAIZ_MAXLONG && bb < RAIZ_MAXLONG) {
        *r = a * b;         /* camino rapido: cabe seguro */
        return 1;
    }

    limite = RACIONAL_MAXLONG / bb;
    if (aa > limite) return 0;

    *r = a * b;
    return 1;
}

void racional_normalizar(Racional *r) {
    long g;
    long n = r->num;
    long d = r->den;

    if (d < 0) {           /* el signo vive en el numerador, siempre */
        n = -n;
        d = -d;
    }
    if (n == 0) {          /* un solo cero: 0/1 */
        r->num = 0;
        r->den = 1;
        return;
    }
    g = mcd(n, d);
    if (g > 1) {
        n = n / g;
        d = d / g;
    }
    r->num = n;
    r->den = d;
}

/* a/b + c/d, reduciendo ANTES de multiplicar en vez de despues.
 *
 * La forma ingenua (a*d + c*b) / (b*d) desborda mucho antes: con
 * denominadores 1000 y 1001 el producto ya son seis cifras que luego hay
 * que multiplicar por los numeradores. Usando g = mcd(b, d) el
 * denominador comun es b*(d/g), que con denominadores parecidos es
 * DRASTICAMENTE mas pequeno -- con b == d es directamente b. */
static int sumar_con_signo(const Racional *a, const Racional *b, int restar,
                           Racional *r) {
    long g, db, bb, t1, t2, num, den;

    g = mcd(a->den, b->den);
    db = b->den / g;
    bb = a->den / g;

    if (!entero_multiplicar(a->num, db, &t1)) return 0;
    if (!entero_multiplicar(b->num, bb, &t2)) return 0;

    if (restar) {
        if (!entero_restar(t1, t2, &num)) return 0;
    } else {
        if (!entero_sumar(t1, t2, &num)) return 0;
    }
    if (!entero_multiplicar(a->den, db, &den)) return 0;

    r->num = num;
    r->den = den;
    racional_normalizar(r);
    return 1;
}

int racional_sumar(const Racional *a, const Racional *b, Racional *r) {
    return sumar_con_signo(a, b, 0, r);
}

int racional_restar(const Racional *a, const Racional *b, Racional *r) {
    return sumar_con_signo(a, b, 1, r);
}

/* (a/b) * (c/d), cruzando los MCD antes de multiplicar.
 *
 * Mismo motivo que en la suma: (2/3) * (3/2) sin cruzar calcula 6/6 y
 * luego reduce; cruzando calcula 1/1 directamente y nunca genera el 6.
 * Con numeros grandes esa diferencia es la que separa "cabe" de
 * "desborda". */
static int multiplicar_partes(long an, long ad, long bn, long bd,
                              Racional *r) {
    long g1, g2, n1, d2, n2, d1, num, den;

    g1 = mcd(an, bd);
    g2 = mcd(bn, ad);

    n1 = an / g1;
    d2 = bd / g1;
    n2 = bn / g2;
    d1 = ad / g2;

    if (!entero_multiplicar(n1, n2, &num)) return 0;
    if (!entero_multiplicar(d1, d2, &den)) return 0;

    r->num = num;
    r->den = den;
    racional_normalizar(r);
    return 1;
}

int racional_multiplicar(const Racional *a, const Racional *b, Racional *r) {
    return multiplicar_partes(a->num, a->den, b->num, b->den, r);
}

int racional_dividir(const Racional *a, const Racional *b, Racional *r) {
    if (b->num == 0) return 0;   /* el llamante ya deberia haberlo mirado */
    /* dividir por c/d es multiplicar por d/c; el signo lo recoloca
     * racional_normalizar() dentro de multiplicar_partes() */
    return multiplicar_partes(a->num, a->den, b->den, b->num, r);
}

int racional_comparar(const Racional *a, const Racional *b, int *signo) {
    long izq, der;

    /* Atajo por signo: si uno es negativo y el otro no, no hace falta
     * multiplicar nada -- y este caso es el que mas veces evita un
     * desbordamiento innecesario. */
    if (a->num < 0 && b->num >= 0) { *signo = -1; return 1; }
    if (a->num >= 0 && b->num < 0) { *signo =  1; return 1; }

    /* Los dos denominadores son positivos, asi que el producto cruzado
     * conserva el sentido de la desigualdad. */
    if (!entero_multiplicar(a->num, b->den, &izq)) return 0;
    if (!entero_multiplicar(b->num, a->den, &der)) return 0;

    if (izq < der)      *signo = -1;
    else if (izq > der) *signo = 1;
    else                *signo = 0;
    return 1;
}

int racional_de_celda(CellIdx c, Racional *r) {
    unsigned char t = GetTag(c);

    if (t == TINT) {
        r->num = GetIntValue(c);
        r->den = 1;
        return 1;
    }
    if (t == TRAT) {
        CellIdx inner = GetCar(c);
        CellIdx numcell = GetCar(inner);
        CellIdx dencell = GetCdr(inner);
        r->num = GetIntValue(numcell);
        r->den = GetIntValue(dencell);
        if (r->den == 0) return 0;   /* no deberia existir; defensivo */
        return 1;
    }
    return 0;
}

CellIdx racional_a_celda(const Racional *r) {
    Racional n = *r;

    racional_normalizar(&n);
    if (n.den == 1) {
        return MakeInt(n.num);   /* colapso a entero: UNA representacion */
    }
    return MakeRat(n.num, n.den);
}

CellIdx MakeRacional(long n, long d) {
    Racional r;
    r.num = n;
    r.den = d;
    return racional_a_celda(&r);
}

float racional_como_float(const Racional *r) {
    float fn = (float)r->num;
    float fd = (float)r->den;
    return fn / fd;
}
