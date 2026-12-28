# Nave entre Aneis - build isolado (nao toca nos demais jogos do repo)
.RECIPEPREFIX = >
CLANG ?= clang
CFLAGS := --target=wasm32 -O2 -nostdlib -Wall -Wextra -Wl,--no-entry -Wl,--export-all -Wl,--initial-memory=1048576

all: web/nave.wasm

web/nave.wasm: src/nave.c
> $(CLANG) $(CFLAGS) -o $@ $<

teste: web/nave.wasm
> node teste/teste.mjs

servir: web/nave.wasm
> python3 -m http.server 8765 --directory web

limpar:
> rm -f web/nave.wasm

.PHONY: all teste servir limpar
