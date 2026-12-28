/* Nave entre Aneis - nucleo original em C para WebAssembly (freestanding).
   Sem libc/libm: compila com clang --target=wasm32 -nostdlib.
   Mecanica: voo continuo entre predios, aneis de treino em sequencia,
   direcao com inercia, turbo/freio, colisao, casco, tempo e pontuacao. */
#define MAX_PREDIOS 72
#define MAX_ANEIS 24
/* entradas (bits vindos do hospedeiro JS) */
#define IN_ESQ 1
#define IN_DIR 2
#define IN_CIMA 4
#define IN_BAIXO 8
#define IN_TURBO 16
#define IN_FREIO 32
/* estados: 0 jogando, 1 concluido, 2 fim de jogo */
typedef struct { float x, z, largura, altura, profundidade; } Predio;
typedef struct { float x, y, z, raio; int estado; } Anel; /* 0 pendente 1 passou 2 perdeu */
static Predio predios[MAX_PREDIOS];
static Anel aneis[MAX_ANEIS];
static unsigned rng;
static float nave_x, nave_y, nave_z, vel_x, vel_y, velocidade;
static float tempo, casco, invulneravel, ultimo_evento;
static int pontos, nivel, estado, anel_atual, passados, perdidos, colisoes;
static float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static float absf(float v) { return v < 0 ? -v : v; }
static unsigned proximo(void) { rng = rng * 1664525u + 1013904223u; return rng >> 8; }
static float faixa(float a, float b) { return a + (b - a) * ((float)(proximo() % 10000u) / 10000.0f); }
static void gerar_predio(int i, float z) {
  float lado = (i % 2 == 0) ? -1.0f : 1.0f;
  predios[i].x = lado * faixa(17.0f, 46.0f);
  predios[i].z = z;
  predios[i].largura = faixa(8.0f, 16.0f);
  predios[i].altura = faixa(10.0f, 42.0f);
  predios[i].profundidade = faixa(8.0f, 16.0f);
}
void iniciar(int nivel_inicial, unsigned semente) {
  int i; float z;
  nivel = nivel_inicial < 1 ? 1 : nivel_inicial;
  rng = semente ? semente : 1234567u;
  nave_x = 0; nave_y = 16; nave_z = 0; vel_x = 0; vel_y = 0;
  velocidade = 24.0f + (float)nivel * 3.0f;
  tempo = 80.0f; casco = 100.0f; invulneravel = 0; ultimo_evento = 0;
  pontos = 0; estado = 0; anel_atual = 0; passados = 0; perdidos = 0; colisoes = 0;
  for (i = 0; i < MAX_PREDIOS; i++) gerar_predio(i, 30.0f + (float)i * 14.0f);
  z = 70.0f;
  for (i = 0; i < MAX_ANEIS; i++) {
    float raio = clampf(7.5f - (float)nivel * 0.45f, 4.2f, 7.5f);
    aneis[i].x = faixa(-17.0f, 17.0f);
    aneis[i].y = faixa(8.0f, 27.0f);
    aneis[i].z = z; aneis[i].raio = raio; aneis[i].estado = 0;
    z += clampf(58.0f - (float)nivel * 3.0f, 38.0f, 58.0f);
  }
}
void passo(float dt, int entrada) {
  int i; float alvo, z_antes;
  if (estado != 0) return;
  dt = clampf(dt, 0.0f, 0.05f);
  tempo -= dt;
  if (tempo <= 0) { tempo = 0; estado = 2; ultimo_evento = -3; return; }
  if (invulneravel > 0) invulneravel -= dt;
  /* direcao com inercia e amortecimento */
  if (entrada & IN_ESQ) vel_x -= 55.0f * dt;
  if (entrada & IN_DIR) vel_x += 55.0f * dt;
  if (entrada & IN_CIMA) vel_y += 48.0f * dt;
  if (entrada & IN_BAIXO) vel_y -= 48.0f * dt;
  vel_x = clampf(vel_x * (1.0f - 1.7f * dt), -24.0f, 24.0f);
  vel_y = clampf(vel_y * (1.0f - 1.7f * dt), -20.0f, 20.0f);
  nave_x = clampf(nave_x + vel_x * dt, -28.0f, 28.0f);
  nave_y = clampf(nave_y + vel_y * dt, 3.0f, 34.0f);
  if (nave_x <= -28.0f || nave_x >= 28.0f) vel_x *= 0.4f;
  if (nave_y <= 3.0f || nave_y >= 34.0f) vel_y *= 0.4f;
  alvo = 24.0f + (float)nivel * 3.0f;
  if (entrada & IN_TURBO) alvo += 18.0f;
  if (entrada & IN_FREIO) alvo -= 13.0f;
  velocidade += clampf(alvo - velocidade, -22.0f * dt, 22.0f * dt);
  z_antes = nave_z;
  nave_z += velocidade * dt;
  /* anel atual: cruzou o plano do anel neste passo? */
  if (anel_atual < MAX_ANEIS) {
    Anel *a = &aneis[anel_atual];
    if (z_antes < a->z && nave_z >= a->z) {
      float dx = nave_x - a->x, dy = nave_y - a->y;
      float d2 = dx * dx + dy * dy;
      if (d2 <= a->raio * a->raio) {
        float precisao = 1.0f - d2 / (a->raio * a->raio);
        a->estado = 1; passados++;
        pontos += 100 + (int)(precisao * 100.0f) + nivel * 10;
        tempo += 4.0f; ultimo_evento = 1.0f + precisao;
      } else {
        a->estado = 2; perdidos++; tempo -= 3.0f; ultimo_evento = -1.0f;
      }
      anel_atual++;
      if (anel_atual >= MAX_ANEIS) {
        estado = 1; pontos += (int)tempo * 5 + (int)casco * 2;
      }
    }
  }
  /* predios: colisao e reciclagem a frente da nave */
  for (i = 0; i < MAX_PREDIOS; i++) {
    Predio *p = &predios[i];
    if (invulneravel <= 0 && nave_z > p->z && nave_z < p->z + p->profundidade &&
        absf(nave_x - p->x) < p->largura * 0.5f + 0.9f && nave_y < p->altura) {
      casco -= 34.0f; colisoes++; invulneravel = 1.2f; ultimo_evento = -2.0f;
      vel_x = nave_x < p->x ? -16.0f : 16.0f;
      velocidade *= 0.55f;
      if (casco <= 0) { casco = 0; estado = 2; }
    }
    if (p->z + p->profundidade < nave_z - 25.0f)
      gerar_predio(i, nave_z + 980.0f + faixa(0.0f, 80.0f));
  }
}
float get_x(void) { return nave_x; }
float get_y(void) { return nave_y; }
float get_z(void) { return nave_z; }
float get_vel_x(void) { return vel_x; }
float get_vel_y(void) { return vel_y; }
float get_velocidade(void) { return velocidade; }
float get_tempo(void) { return tempo; }
float get_casco(void) { return casco; }
float get_invulneravel(void) { return invulneravel; }
float get_ultimo_evento(void) { return ultimo_evento; }
int get_pontos(void) { return pontos; }
int get_nivel(void) { return nivel; }
int get_estado(void) { return estado; }
int get_anel_atual(void) { return anel_atual; }
int get_passados(void) { return passados; }
int get_perdidos(void) { return perdidos; }
int get_colisoes(void) { return colisoes; }
int total_predios(void) { return MAX_PREDIOS; }
int total_aneis(void) { return MAX_ANEIS; }
Predio *predios_ptr(void) { return predios; }
Anel *aneis_ptr(void) { return aneis; }
