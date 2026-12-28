# 🛸 Nave entre Anéis (Wasm)

Jogo original de treino de voo: pilote uma nave entre prédios e atravesse **24 anéis dourados em sequência** antes que o tempo ou o casco acabem. Nenhum asset externo — nave, prédios, céu e sons são gerados por código.

## Mecânica

- Voo contínuo para a frente, com direção lateral/vertical com inércia e inclinação da nave.
- **Turbo** e **freio** alteram a velocidade; anéis mais próximos do centro valem mais (100–200 pontos + bônus do nível) e dão **+4s**.
- Anel perdido: **−3s**. Colisão com prédio: **−34% de casco**, empurrão lateral e invulnerabilidade breve.
- Seta-guia aponta para o anel atual; HUD mostra pontos, anéis, tempo, casco, velocidade e nível.
- Ao concluir, o próximo nível é mais rápido, com anéis menores e mais próximos.

## Controles

| Ação | Teclas |
| --- | --- |
| Pilotar | Setas ou `WASD` (ou botões de toque) |
| Turbo | `Shift` |
| Freio | `Ctrl` ou `Espaço` |
| Pausar | `P` ou `Esc` |
| Reiniciar | `R` |
| Som ligado/desligado | `M` |

## Arquitetura (isolada, sem conflito com a `main`)

Tudo vive em `jogos/nave-aneis-wasm/` (+ um workflow próprio). Nenhum arquivo existente do site é alterado.

- `src/nave.c` — núcleo do jogo em C freestanding (sem libc/libm): física, anéis, prédios, colisões, tempo e pontuação.
- `web/index.html` — hospedeiro em canvas: projeção 3D simples, arte procedural original, HUD, teclado/toque e sons via WebAudio. Carrega `nave.wasm`.
- `teste/teste.mjs` — teste de fumaça em Node que instancia o Wasm e simula voo, curva, turbo e resolução de anéis.
- `Makefile` — compila com `clang --target=wasm32` (sem Emscripten).

## Como compilar e jogar

Pré-requisitos: `clang` com alvo wasm32 + `lld`, `make`, Node (para o teste) e Python 3 (para servir).

```sh
cd jogos/nave-aneis-wasm
make teste   # compila web/nave.wasm e roda o teste
make servir  # http://localhost:8765
```

Sem compilar localmente: o workflow **Nave entre Anéis (Wasm)** no GitHub Actions compila, testa e publica o artefato `nave-aneis-web` (página + `nave.wasm`); basta servir essa pasta por HTTP.
