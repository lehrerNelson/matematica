/* matematica.c - nucleo C compilado para WebAssembly (Emscripten).
 * Isolado em wasm-container/: nao altera nenhum arquivo existente da main.
 * Funcoes exportadas sao chamadas do JavaScript via cwrap (ver web/index.html). */
#include <math.h>
#include <stdlib.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#define EMSCRIPTEN_KEEPALIVE
#endif

EMSCRIPTEN_KEEPALIVE
long mdc(long a, long b) {
  a = labs(a); b = labs(b);
  while (b != 0) { long r = a % b; a = b; b = r; }
  return a;
}

EMSCRIPTEN_KEEPALIVE
long mmc(long a, long b) {
  if (a == 0 || b == 0) return 0;
  return labs(a / mdc(a, b) * b);
}

EMSCRIPTEN_KEEPALIVE
double fatorial(int n) {
  if (n < 0) return -1.0;
  double r = 1.0;
  for (int i = 2; i <= n; i++) r *= (double)i;
  return r;
}

EMSCRIPTEN_KEEPALIVE
int eh_primo(long n) {
  if (n < 2) return 0;
  if (n % 2 == 0) return n == 2;
  for (long d = 3; d * d <= n; d += 2)
    if (n % d == 0) return 0;
  return 1;
}

EMSCRIPTEN_KEEPALIVE
double fibonacci(int n) {
  if (n < 0) return -1.0;
  double a = 0.0, b = 1.0;
  for (int i = 0; i < n; i++) { double t = a + b; a = b; b = t; }
  return a;
}

/* Discriminante de ax^2+bx+c; as raizes sao calculadas na pagina a partir dele. */
EMSCRIPTEN_KEEPALIVE
double discriminante(double a, double b, double c) {
  return b * b - 4.0 * a * c;
}
