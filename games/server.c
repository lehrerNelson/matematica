/* Servidor HTTP minimo do container games (somente rede interna).
   Rotas em lista branca: Rock Ritmo (main.wasm) e engine Quake
   WebAssembly (Qwasm, GPL). Nenhum dado do Quake (pak) e servido:
   o visitante fornece o proprio PAK0.PAK shareware no navegador. */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
static const struct { const char *rota, *arquivo, *tipo; } ROTAS[] = {
  {"/", "/srv/index.html", "text/html; charset=utf-8"},
  {"/main.wasm", "/srv/main.wasm", "application/wasm"},
  {"/quake/", "/srv/quake/index.html", "text/html; charset=utf-8"},
  {"/quake/index.html", "/srv/quake/index.html", "text/html; charset=utf-8"},
  {"/quake/index.js", "/srv/quake/index.js", "text/javascript"},
  {"/quake/index.wasm", "/srv/quake/index.wasm", "application/wasm"},
  {"/quake/index.data", "/srv/quake/index.data", "application/octet-stream"},
  {"/quake/gnu.txt", "/srv/quake/gnu.txt", "text/plain; charset=utf-8"},
  {"/quake/README.md", "/srv/quake/README.md", "text/plain; charset=utf-8"},
  {"/quake/QUAKE.md", "/srv/quake/QUAKE.md", "text/plain; charset=utf-8"},
};
static void responde(int c, const char *status, const char *tipo,
                     const char *arquivo) {
  char cab[512];
  FILE *f = arquivo ? fopen(arquivo, "rb") : NULL;
  if (arquivo && !f) { status = "404 Not Found"; tipo = "text/plain"; }
  long tam = 0;
  if (f) { fseek(f, 0, SEEK_END); tam = ftell(f); fseek(f, 0, SEEK_SET); }
  int n = snprintf(cab, sizeof cab,
    "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %ld\r\n"
    "Cache-Control: no-store\r\nConnection: close\r\n\r\n",
    status, tipo, tam);
  send(c, cab, n, MSG_NOSIGNAL);
  if (f) {
    char buf[16384]; size_t r;
    while ((r = fread(buf, 1, sizeof buf, f)) > 0)
      if (send(c, buf, r, MSG_NOSIGNAL) < 0) break;
    fclose(f);
  }
}
int main(void) {
  int s = socket(AF_INET, SOCK_STREAM, 0), um = 1;
  setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &um, sizeof um);
  struct sockaddr_in a = {0};
  a.sin_family = AF_INET; a.sin_port = htons(8084);
  a.sin_addr.s_addr = htonl(INADDR_ANY);
  if (bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 64)) return 1;
  for (;;) {
    int c = accept(s, NULL, NULL);
    if (c < 0) continue;
    struct timeval tv = {5, 0};
    setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    char req[4096] = {0};
    int r = recv(c, req, sizeof req - 1, 0);
    char metodo[16] = {0}, caminho[1024] = {0};
    if (r > 0) sscanf(req, "%15s %1023s", metodo, caminho);
    char *q = strchr(caminho, '?'); if (q) *q = 0;
    const char *arquivo = NULL, *tipo = "text/plain";
    if (!strcmp(metodo, "GET"))
      for (unsigned i = 0; i < sizeof ROTAS / sizeof ROTAS[0]; i++)
        if (!strcmp(caminho, ROTAS[i].rota)) {
          arquivo = ROTAS[i].arquivo; tipo = ROTAS[i].tipo; break;
        }
    if (arquivo) responde(c, "200 OK", tipo, arquivo);
    else responde(c, "404 Not Found", "text/plain", NULL);
    close(c);
  }
}
