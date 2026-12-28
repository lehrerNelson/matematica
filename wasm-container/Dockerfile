# Container isolado do site C/WebAssembly.
# Contexto de build: esta pasta (wasm-container/). Nao usa nem altera os
# servicos existentes (apache/auth/arquivario/web) da main.

# --- Etapa 1: compila o C para WebAssembly ---
FROM emscripten/emsdk:3.1.74 AS build
WORKDIR /src
COPY src/matematica.c .
RUN emcc matematica.c -O2 -lm \
      -sMODULARIZE=1 -sEXPORT_NAME=Matematica \
      -sEXPORTED_RUNTIME_METHODS=cwrap \
      -o matematica.js

# --- Etapa 2: serve o site estatico + .wasm ---
FROM nginx:alpine
COPY nginx.conf /etc/nginx/conf.d/default.conf
COPY web/index.html /usr/share/nginx/html/index.html
COPY --from=build /src/matematica.js /usr/share/nginx/html/matematica.js
COPY --from=build /src/matematica.wasm /usr/share/nginx/html/matematica.wasm
EXPOSE 80
HEALTHCHECK --interval=30s --timeout=3s \
  CMD wget -q -O /dev/null http://127.0.0.1/ || exit 1
