# Rock Ritmo: logica em C compilada para WebAssembly
FROM alpine:latest AS ritmo
RUN apk add --no-cache clang lld
WORKDIR /src
COPY main.c .
RUN clang --target=wasm32 -O2 -nostdlib -Wl,--no-entry -Wl,--export-all -o main.wasm main.c

# Quake: engine Qwasm (GPL, fonte do Quake liberado pela id Software)
# compilada com Emscripten a partir do fonte, commit fixado.
# Nenhum dado do jogo (pak) entra na imagem: ver QUAKE.md.
FROM emscripten/emsdk:latest AS quake
RUN apt-get update && apt-get install -y --no-install-recommends git ca-certificates && rm -rf /var/lib/apt/lists/*
RUN git clone https://github.com/GMH-Code/Qwasm.git /qwasm \
 && cd /qwasm && git checkout f56b5e71e4be8effede29bae1785a5306dcc0249 \
 && cd WinQuake && make -f Makefile.emscripten -j4

FROM alpine:latest
RUN apk add --no-cache gcc musl-dev
WORKDIR /srv
COPY server.c QUAKE.md quake-shell.html /tmp/
RUN gcc -O2 -o /srv/server /tmp/server.c \
 && printf 'games' > /srv/index.html \
 && mkdir -p /srv/quake
COPY --from=ritmo /src/main.wasm /srv/main.wasm
COPY --from=quake /qwasm/WinQuake/index.js /qwasm/WinQuake/index.wasm /qwasm/WinQuake/index.data /srv/quake/
COPY --from=quake /qwasm/gnu.txt /qwasm/README.md /srv/quake/
COPY QUAKE.md /srv/quake/QUAKE.md
COPY quake-shell.html /srv/quake/index.html
USER nobody
EXPOSE 8084
CMD ["/srv/server"]
