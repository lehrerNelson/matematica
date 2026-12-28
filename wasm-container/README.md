# Site C/WebAssembly (paralelo, isolado)

Branch: `feature/wasm-container`. Tudo aqui é **arquivo novo** — nenhum
arquivo existente da `main` foi editado, para o merge não conflitar com
o trabalho em andamento nela (`index.html`, `docker-compose.yml`,
`apache/`, `auth/`, `arquivario/`, `web/`, `game.c` ficam intocados).

## Estrutura

- `src/matematica.c` — núcleo em C: `mdc`, `mmc`, `fatorial`, `eh_primo`,
  `fibonacci`, `discriminante` (exportados com `EMSCRIPTEN_KEEPALIVE`).
- `web/index.html` — página que carrega `matematica.js`/`.wasm` e chama o C
  via `cwrap`.
- `Dockerfile` — multi-stage: `emscripten/emsdk` compila o C; `nginx:alpine`
  serve o site.
- `nginx.conf` — MIME `application/wasm`.
- `../docker-compose.wasm.yml` — compose separado (projeto
  `matematica-wasm`, porta **8091**, livre: 8080/8081/8082/8090 já são usadas).
- `../.github/workflows/wasm.yml` — CI que builda o container e confere
  `/`, `/matematica.js` e `/matematica.wasm` (só dispara em `wasm-container/**`).

## Rodar

```sh
docker compose -f docker-compose.wasm.yml up --build
# http://localhost:8091
```

Sem Docker, com Emscripten instalado:

```sh
emcc wasm-container/src/matematica.c -O2 -lm -sMODULARIZE=1 -sEXPORT_NAME=Matematica \
  -sEXPORTED_RUNTIME_METHODS=cwrap -o wasm-container/web/matematica.js
python3 -m http.server -d wasm-container/web 8091
```

## Worktree (trabalhar em paralelo sem trocar de branch)

```sh
git fetch origin
git worktree add ../matematica-wasm feature/wasm-container
cd ../matematica-wasm
docker compose -f docker-compose.wasm.yml up --build
# ao terminar: git worktree remove ../matematica-wasm
```

## Merge futuro

Como só há arquivos novos, o merge em `main` é limpo. A integração com o
site atual (link a partir do `index.html` ou rota no proxy) fica para um
passo separado, já sobre a `main` atualizada.
