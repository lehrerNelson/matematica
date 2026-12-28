// Teste de fumaca do nucleo Wasm: instancia, voa, vira e acelera.
import { readFileSync } from 'node:fs';
import assert from 'node:assert/strict';
const bytes = readFileSync(new URL('../web/nave.wasm', import.meta.url));
const { instance } = await WebAssembly.instantiate(bytes, {});
const w = instance.exports;
for (const nome of ['iniciar','passo','get_x','get_z','get_velocidade','get_estado','total_aneis','total_predios','predios_ptr','aneis_ptr','memory'])
  assert.ok(nome in w, 'exportacao ausente: ' + nome);
w.iniciar(1, 42);
assert.equal(w.total_aneis(), 24);
assert.equal(w.total_predios(), 72);
assert.equal(w.get_estado(), 0);
const z0 = w.get_z();
for (let i = 0; i < 120; i++) w.passo(1 / 60, 2 | 16); // direita + turbo
assert.ok(w.get_z() > z0 + 40, 'nave deveria avancar entre os predios');
assert.ok(w.get_x() > 1, 'nave deveria virar para a direita');
assert.ok(w.get_velocidade() > 35, 'turbo deveria acelerar');
for (let i = 0; i < 60 * 20; i++) w.passo(1 / 60, 0);
assert.ok(w.get_anel_atual() > 0, 'aneis deveriam ser resolvidos em sequencia');
assert.ok(Number.isFinite(w.get_tempo()) && Number.isFinite(w.get_casco()));
console.log('OK nave-aneis: z=%s x=%s aneis=%s pontos=%s estado=%s',
  w.get_z().toFixed(1), w.get_x().toFixed(1), w.get_anel_atual(), w.get_pontos(), w.get_estado());
