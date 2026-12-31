#define _GNU_SOURCE
#include <crypt.h>
#include <ctype.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
static void param(const char *b, const char *n, char *o, size_t z) {
    o[0] = 0;
    char p[64];
    snprintf(p, sizeof p, "%s=", n);
    const char *q = strstr(b, p);
    if (!q)
        return;
    q += strlen(p);
    size_t i = 0;
    while (*q && *q != '&' && *q != ' ' && i + 1 < z) {
        if (*q == '%' && isxdigit(q[1]) && isxdigit(q[2])) {
            char h[3] = {q[1], q[2], 0};
            o[i++] = (char)strtol(h, 0, 16);
            q += 3;
        } else if (*q == '+') {
            o[i++] = ' ';
            q++;
        } else
            o[i++] = *q++;
    }
    o[i] = 0;
}
static void lower(char *s) {
    for (; *s; s++)
        *s = tolower((unsigned char)*s);
}
static void digits(char *s) {
    char *o = s;
    for (char *p = s; *p; p++)
        if (isdigit((unsigned char)*p))
            *o++ = *p;
    *o = 0;
    if ((strlen(s) == 12 || strlen(s) == 13) && s[0] == '5' && s[1] == '5')
        memmove(s, s + 2, strlen(s) - 1);
}
static void esc(const char *in, char *out, size_t z) {
    size_t i = 0;
    for (const char *p = in; *p && i + 2 < z; p++) {
        if (*p == '\'')
            out[i++] = '\'';
        out[i++] = *p;
    }
    out[i] = 0;
}
static int sql(const char *q) {
    char cmd[4096];
    snprintf(cmd, sizeof cmd,
             "PGPASSWORD=$POSTGRES_PASSWORD psql -h postgres -U $POSTGRES_USER -d $POSTGRES_DB -v "
             "ON_ERROR_STOP=1 -qAt <<'SQL'\n%s\nSQL",
             q);
    FILE *f = popen(cmd, "r");
    if (!f)
        return -1;
    char buf[256] = {0};
    fgets(buf, sizeof buf, f);
    int rc = pclose(f);
    return rc == 0 ? atoi(buf) : -1;
}
int main() {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    int o = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &o, sizeof o);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_port = htons(8082);
    a.sin_addr.s_addr = INADDR_ANY;
    bind(s, (void *)&a, sizeof a);
    listen(s, 16);
    srand(time(0) ^ getpid());
    sql("CREATE TABLE IF NOT EXISTS cadastros (chave TEXT PRIMARY KEY, email TEXT, telefone TEXT, "
        "status TEXT NOT NULL DEFAULT 'pendente', senha_hash TEXT, criado_em TIMESTAMPTZ NOT NULL "
        "DEFAULT now()); ALTER TABLE cadastros ADD COLUMN IF NOT EXISTS telefone TEXT; ALTER TABLE "
        "cadastros ADD COLUMN IF NOT EXISTS senha_hash TEXT; UPDATE cadastros SET email=NULL WHERE "
        "email=''; ALTER TABLE cadastros ADD COLUMN IF NOT EXISTS deleted_at TIMESTAMPTZ; CREATE "
        "TABLE IF NOT EXISTS historico_cadastros(id BIGSERIAL PRIMARY KEY,chave TEXT NOT NULL,acao "
        "TEXT NOT NULL,criado_em TIMESTAMPTZ NOT NULL DEFAULT now()); ALTER TABLE cadastros SET "
        "(autovacuum_enabled=true); CREATE UNIQUE INDEX IF NOT EXISTS cadastros_email_uniq ON "
        "cadastros(email) WHERE email IS NOT NULL; ALTER TABLE cadastros ADD COLUMN IF NOT EXISTS "
        "nome TEXT; ALTER TABLE cadastros ADD COLUMN IF NOT EXISTS sobrenome TEXT; ALTER TABLE "
        "cadastros ADD COLUMN IF NOT EXISTS idade TEXT; ALTER TABLE cadastros ADD COLUMN IF NOT "
        "EXISTS casa TEXT; ALTER TABLE cadastros ADD COLUMN IF NOT EXISTS email_pendente TEXT; "
        "ALTER TABLE cadastros ADD COLUMN IF NOT EXISTS exclusao_solicitada_em TIMESTAMPTZ; ALTER "
        "TABLE cadastros ADD COLUMN IF NOT EXISTS retencao_ate TIMESTAMPTZ; CREATE TABLE IF NOT "
        "EXISTS sessoes(token_hash TEXT PRIMARY KEY,chave TEXT NOT NULL,expira_em TIMESTAMPTZ NOT "
        "NULL); CREATE UNIQUE INDEX IF NOT EXISTS cadastros_telefone_uniq ON cadastros(telefone) "
        "WHERE telefone IS NOT NULL;");
    while (1) {
        int c = accept(s, 0, 0);
        char buf[8192] = {0};
        recv(c, buf, sizeof buf - 1, 0);
        char nome[128], sob[128], idade[16], email[256], tel[64], senha[256], confirma[256],
            casa[32];
        param(buf, "nome", nome, sizeof nome);
        param(buf, "sobrenome", sob, sizeof sob);
        param(buf, "idade", idade, sizeof idade);
        param(buf, "email", email, sizeof email);
        param(buf, "telefone", tel, sizeof tel);
        param(buf, "senha", senha, sizeof senha);
        param(buf, "confirma", confirma, sizeof confirma);
        if (strcmp(senha, confirma)) {
            char resp[512];
            snprintf(resp, sizeof resp,
                     "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain; "
                     "charset=utf-8\r\nAccess-Control-Allow-Origin: *\r\n\r\nSenhas diferentes. "
                     "Confira a confirmacao da senha.");
            send(c, resp, strlen(resp), 0);
            close(c);
            continue;
        }
        param(buf, "casa", casa, sizeof casa);
        if (strcmp(casa, "Grifinoria") && strcmp(casa, "Sonserina") && strcmp(casa, "Corvinal") &&
            strcmp(casa, "Lufa-Lufa"))
            strcpy(casa, "-");
        lower(email);
        digits(tel);
        char ee[512], et[128];
        esc(email, ee, sizeof ee);
        esc(tel, et, sizeof et);
        char q[1024];
        if (strlen(email) <= 17 || strcmp(email + strlen(email) - 17, "@escola.pr.gov.br") ||
            strlen(tel) < 8 || strlen(senha) < 4) {
            const char *r = "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain; "
                            "charset=utf-8\r\nAccess-Control-Allow-Origin: *\r\n\r\npreencha "
                            "email, telefone e senha validos\n";
            send(c, r, strlen(r), 0);
            close(c);
            continue;
        }
        snprintf(q, sizeof q,
                 "SELECT count(*) FROM cadastros WHERE email='%s' AND status<>'removido'", ee);
        if (sql(q) > 0) {
            const char *r =
                "HTTP/1.1 409 Conflict\r\nContent-Type: text/plain; "
                "charset=utf-8\r\nAccess-Control-Allow-Origin: *\r\n\r\nemail ja cadastrado\n";
            send(c, r, strlen(r), 0);
            close(c);
            continue;
        }
        snprintf(q, sizeof q,
                 "SELECT count(*) FROM cadastros WHERE telefone='%s' AND status<>'removido'", et);
        if (sql(q) > 0) {
            const char *r =
                "HTTP/1.1 409 Conflict\r\nContent-Type: text/plain; "
                "charset=utf-8\r\nAccess-Control-Allow-Origin: *\r\n\r\ntelefone ja cadastrado\n";
            send(c, r, strlen(r), 0);
            close(c);
            continue;
        }
        snprintf(q, sizeof q,
                 "SELECT coalesce(max(substring(chave from 1 for 4)::int),0) FROM cadastros");
        int seq = sql(q) + 1;
        char chave[32];
        snprintf(chave, sizeof chave, "%04d-a", seq);
        char salt[64];
        snprintf(salt, sizeof salt, "$6$%08x%08x$", rand(), rand());
        struct crypt_data cd = {0};
        char *hash = crypt_r(senha, salt, &cd);
        char eh[512];
        esc(hash ? hash : "", eh, sizeof eh);

        snprintf(q, sizeof q,
                 "INSERT INTO cadastros "
                 "(chave,nome,sobrenome,idade,email,telefone,status,senha_hash,casa) VALUES "
                 "('%s','%s','%s','%s','%s','%s','pendente','%s','%s')",
                 chave, nome, sob, idade, ee, et, eh, casa);
        int rc = sql(q);
        if (rc >= 0) {
            FILE *f = fopen("/dados/cadastros.txt", "a");
            if (f) {
                fprintf(f, "%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\tpendente\n", chave, nome, sob, idade,
                        email, tel, hash ? hash : "");
                fclose(f);
            }
        }
        char resp[512];
        snprintf(resp, sizeof resp,
                 "HTTP/1.1 %s\r\nContent-Type: text/plain; "
                 "charset=utf-8\r\nAccess-Control-Allow-Origin: *\r\n\r\n%s\n",
                 rc >= 0 ? "200 OK" : "409 Conflict",
                 rc >= 0 ? chave : "email ou telefone ja cadastrado");
        send(c, resp, strlen(resp), 0);
        close(c);
    }
    return 0;
}
