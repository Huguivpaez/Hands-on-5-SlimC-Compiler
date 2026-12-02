/* Prueba valida adicional: operadores, ambitos y comentarios.
   Este comentario ocupa varias lineas. */
#include <stdio.h>
const double FACTOR = 2.0;
#include <stdlib.h>
#define MAX 10
#define PI 3.14
#define MENSAJE "valor = %.2f\n"
const int BASE = 5;

double escalar(int a, double b) {
    const double factor = FACTOR;
    double resultado = a * b * factor;
    if (!(a == 0) && a != MAX || b >= PI) {
        resultado = resultado + 1;
    }
    if (a <= BASE) {
        int interno = a;
        resultado = resultado + interno;
    } else {
        resultado = -resultado;
    }
    while (a < BASE && resultado > 0.0) {
        a = a + 1;
    }
    return resultado;
}

int main() {
    int x = 1;
    {
        double x = .5e+1; // Sombreado en un bloque distinto.
        printf(MENSAJE, x);
    }
    double y = escalar(x, 2); // Promocion int a double.
    printf(MENSAJE, y);
    return +0;
}
