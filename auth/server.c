#define _GNU_SOURCE
static char chave2[64], nome2[128], casa2[64];
#include <crypt.h>
#include <ctype.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
static void sendall(int c, const char *s) { send(c, s, strlen(s), 0); }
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
static int valido(const char *e) {
    for (const char *p = e; *p; p++)
        if (!(isalnum((unsigned char)*p) || strchr("@._%+-", *p)))
            return 0;
    return strchr(e, '@') != 0;
}
static void sql(const char *q, char *out, size_t z) {
    if (out && z)
        out[0] = 0;
    char cmd[4096];
    snprintf(cmd, sizeof cmd,
             "PGPASSWORD=$POSTGRES_PASSWORD psql -h postgres -U $POSTGRES_USER -d $POSTGRES_DB "
             "-qAt -F '|' <<'SQL'\n%s\nSQL",
             q);
    FILE *f = popen(cmd, "r");
    if (!f)
        return;
    if (out && z)
        fgets(out, z, f);
    pclose(f);
    if (out && z)
        out[strcspn(out, "\n")] = 0;
}
void tok_put(char *e, char *t, char *tipo) {
    char q[1024], ee[512], et[256], out[64];
    esc(e, ee, sizeof ee);
    esc(t, et, sizeof et);
    snprintf(q, sizeof q,
             "CREATE TABLE IF NOT EXISTS tokens(email TEXT NOT NULL,token TEXT NOT NULL,tipo TEXT "
             "NOT NULL,expira_em TIMESTAMPTZ NOT NULL DEFAULT now()+interval '24 hours',criado_em "
             "TIMESTAMPTZ NOT NULL DEFAULT now());INSERT INTO tokens(email,token,tipo) "
             "VALUES('%s',md5('%s'),'%s')",
             ee, et, tipo);
    sql(q, out, sizeof out);
}
int tok_ok(char *e, char *t, char *tipo) {
    char q[1024], ee[512], et[256], out[64] = {0};
    esc(e, ee, sizeof ee);
    esc(t, et, sizeof et);
    snprintf(q, sizeof q,
             "SELECT count(*) FROM tokens WHERE email='%s' AND token=md5('%s') AND tipo='%s' AND "
             "expira_em>now()",
             ee, et, tipo);
    sql(q, out, sizeof out);
    return atoi(out) > 0;
}
void tok_del(char *e, char *tipo) {
    char q[1024], ee[512], out[64];
    esc(e, ee, sizeof ee);
    snprintf(q, sizeof q, "DELETE FROM tokens WHERE email='%s' AND tipo='%s'", ee, tipo);
    sql(q, out, sizeof out);
}
void tok_email(char *t, char *tipo, char *out, int n) {
    char q[1024], et[256];
    esc(t, et, sizeof et);
    snprintf(q, sizeof q,
             "SELECT email FROM tokens WHERE token=md5('%s') AND tipo='%s' AND expira_em>now() "
             "ORDER BY criado_em DESC LIMIT 1",
             et, tipo);
    sql(q, out, n);
}
static void sqlall(char *q, char *out, int n) {
    char cmd[4096];
    snprintf(
        cmd, sizeof cmd,
        "PGPASSWORD=%c%s%c psql -h postgres -U nelson -d matematica -tA -F%c|%c <<%cSQL%c\n%s\nSQL",
        39, getenv("POSTGRES_PASSWORD") ? getenv("POSTGRES_PASSWORD") : "", 39, 39, 39, 39, 39, q);
    FILE *f = popen(cmd, "r");
    out[0] = 0;
    if (f) {
        int r = fread(out, 1, n - 1, f);
        out[r] = 0;
        pclose(f);
    }
}
static void backup_sync() {
    char cmd[2048];
    snprintf(cmd, sizeof cmd,
             "PGPASSWORD=%c%s%c psql -h postgres -U nelson -d matematica -tA -F%c\t%c -c \"SELECT "
             "chave,nome,sobrenome,idade,email,telefone,senha_hash,COALESCE(casa,%c-%c),status "
             "FROM cadastros WHERE status<>%cremovido%c ORDER BY chave;\" > /dados/cadastros.txt",
             39, getenv("POSTGRES_PASSWORD") ? getenv("POSTGRES_PASSWORD") : "", 39, 39, 39, 39, 39,
             39, 39);
    system(cmd);
}
static char *escv(const char *s) {
    static char b[8][512];
    static int i;
    i = (i + 1) % 8;
    esc(s, b[i], 511);
    return b[i];
}
static void resp_txt(int c, int code, char *body) {
    char r[12000];
    snprintf(
        r, sizeof r,
        "HTTP/1.1 %d %s\r\nContent-Type: text/plain; charset=utf-8\r\nConnection: close\r\n\r\n%s",
        code,
        code == 200   ? "OK"
        : code == 401 ? "Unauthorized"
        : code == 403 ? "Forbidden"
        : code == 409 ? "Conflict"
                      : "Bad Request",
        body);
    sendall(c, r);
}
static int rate_ok(const char *buf, const char *acao, int lim) {
    char ip[96] = "local", ident[256] = "", ei[512], ep[256], q[1400], out[64] = "";
    param(buf, "identificador", ident, sizeof ident);
    if (!ident[0])
        param(buf, "id", ident, sizeof ident);
    if (!ident[0])
        param(buf, "email", ident, sizeof ident);
    if (!ident[0])
        param(buf, "telefone", ident, sizeof ident);
    lower(ident);
    const char *h = strcasestr(buf, "\r\nX-Forwarded-For:");
    if (h) {
        h += 18;
        while (*h == 32)
            h++;
        const char *e = strstr(h, "\r\n");
        if (e && e > h) {
            size_t n = (size_t)(e - h);
            if (n >= sizeof ip)
                n = sizeof ip - 1;
            memcpy(ip, h, n);
            ip[n] = 0;
            char *cm = strrchr(ip, 44);
            if (cm)
                memmove(ip, cm + 1, strlen(cm + 1) + 1);
            while (ip[0] == 32)
                memmove(ip, ip + 1, strlen(ip));
        }
    }
    for (char *p = ip; *p; p++)
        if (!isalnum((unsigned char)*p) && !strchr(".-:_@+", *p))
            *p = 95;
    for (char *p = ident; *p; p++)
        if (!isalnum((unsigned char)*p) && !strchr(".-:_@+", *p))
            *p = 95;
    esc(ident, ei, sizeof ei);
    esc(ip, ep, sizeof ep);
    sql("CREATE TABLE IF NOT EXISTS tentativas(acao TEXT,ip TEXT,identificador TEXT,criado_em "
        "TIMESTAMPTZ DEFAULT now())",
        out, sizeof out);
    snprintf(q, sizeof q, "DELETE FROM tentativas WHERE criado_em<now()-interval %c1 day%c", 39,
             39);
    sql(q, out, sizeof out);
    snprintf(q, sizeof q,
             "SELECT count(*) FROM tentativas WHERE acao=%c%s%c AND ip=%c%s%c AND "
             "identificador=%c%s%c AND criado_em>now()-interval %c15 minutes%c",
             39, acao, 39, 39, ep, 39, 39, ei, 39, 39, 39);
    out[0] = 0;
    sql(q, out, sizeof out);
    int n = atoi(out);
    if (n >= 3)
        sleep(n > 5 ? 5 : n);
    if (n >= lim)
        return 0;
    snprintf(q, sizeof q,
             "INSERT INTO tentativas(acao,ip,identificador) VALUES(%c%s%c,%c%s%c,%c%s%c)", 39, acao,
             39, 39, ep, 39, 39, ei, 39);
    sql(q, out, sizeof out);
    return 1;
}
int main() {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    int o = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &o, sizeof o);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_port = htons(8081);
    a.sin_addr.s_addr = INADDR_ANY;
    bind(s, (void *)&a, sizeof a);
    listen(s, 16);
    srand(time(0) ^ getpid());
    while (1) {
        int c = accept(s, 0, 0);
        char buf[8192] = {0};
        recv(c, buf, sizeof buf - 1, 0);
        char email[256], token[128], id[256], senha[256], confirma[256];
        param(buf, "email", email, sizeof email);
        for (char *q = email; *q; q++)
            *q = tolower(*q);
        param(buf, "token", token, sizeof token);
        param(buf, "id", id, sizeof id);
        param(buf, "senha", senha, sizeof senha);
        param(buf, "confirma", confirma, sizeof confirma);
        lower(email);
        const char *base = getenv("BASE_URL");
        if (!base)
            base = "http://localhost:8000";
        const char *from = getenv("SMTP_USER");
        if (!from)
            from = "almeida.junior.nelson@escola.pr.gov.br";
        {
            const char *acao = 0;
            int lim = 5;
            if (strstr(buf, "POST /login"))
                acao = "login";
            else if (strstr(buf, "/redefinir?") || strstr(buf, "POST /redefinir ")) {
                acao = "redefinir";
                lim = 3;
            } else if (strstr(buf, "/cadastro"))
                acao = "cadastro";
            if (acao && !rate_ok(buf, acao, lim)) {
                resp_txt(c, 429, "muitas tentativas, aguarde alguns minutos");
                close(c);
                continue;
            }
            if (strstr(buf, "/cadastro") &&
                (strlen(email) <= 17 || strcmp(email + strlen(email) - 17, "@escola.pr.gov.br"))) {
                resp_txt(c, 403, "cadastro somente com e-mail @escola.pr.gov.br");
                close(c);
                continue;
            }
        }
        if (strstr(buf, "/cadastro") && strcmp(senha, confirma)) {
            sendall(c, "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain; "
                       "charset=utf-8\r\nAccess-Control-Allow-Origin: *\r\n\r\nSenhas diferentes. "
                       "Confira a confirmacao da senha.\n");
            close(c);
            continue;
        }
        if (strstr(buf, "/redefinir-senha") && strstr(buf, "POST")) {
            int ok = tok_ok(email, token, "redefinir");
            fprintf(stderr, "reset-debug ok=%d tokenlen=%zu senhalen=%zu confirmalen=%zu\n", ok,
                    strlen(token), strlen(senha), strlen(confirma));
            if (ok && strlen(senha) >= 4 && !strcmp(senha, confirma)) {
                tok_del(email, "redefinir");
                char salt[64];
                snprintf(salt, sizeof salt, "$6$%08x%08x$", rand(), rand());
                struct crypt_data cd = {0};
                char *hash = crypt_r(senha, salt, &cd);
                char ee[512], eh[512], q[1024], row[64];
                esc(email, ee, sizeof ee);
                esc(hash ? hash : "", eh, sizeof eh);
                snprintf(
                    q, sizeof q,
                    "UPDATE cadastros SET senha_hash='%s',status='confirmado' WHERE email='%s'", eh,
                    ee);
                sql(q, row, sizeof row);
                FILE *in = fopen("/dados/cadastros.txt", "r");
                FILE *out = fopen("/dados/cadastros.tmp", "w");
                if (in && out) {
                    char l[2048];
                    while (fgets(l, sizeof l, in)) {
                        char *c = strstr(l, email);
                        if (c && hash) {
                            char *fields[16];
                            int nf = 0;
                            char *save = 0;
                            char tmp[2048];
                            strncpy(tmp, l, sizeof tmp - 1);
                            tmp[sizeof tmp - 1] = 0;
                            tmp[strcspn(tmp, "\n")] = 0;
                            for (char *t = strtok_r(tmp, "\t", &save); t && nf < 16;
                                 t = strtok_r(0, "\t", &save))
                                fields[nf++] = t;
                            if (nf >= 8) {
                                fields[6] = hash;
                                fields[7] = "confirmado";
                                for (int i = 0; i < nf; i++)
                                    fprintf(out, "%s%s", fields[i], i + 1 < nf ? "\t" : "\n");
                                continue;
                            }
                        }
                        fputs(l, out);
                    }
                    fclose(in);
                    fclose(out);
                    rename("/dados/cadastros.tmp", "/dados/cadastros.txt");
                }
                sendall(
                    c,
                    "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n\r\n<!doctype "
                    "html><html lang=pt-BR><head><meta charset=utf-8><meta name=viewport "
                    "content='width=device-width,initial-scale=1'><title>Senha "
                    "redefinida</title></head><body "
                    "style='margin:0;min-height:100vh;display:flex;align-items:center;justify-"
                    "content:center;background:linear-gradient(160deg,#0b2a3a,#0f2027);color:#fff;"
                    "font-family:Georgia,serif'><main "
                    "style='background:rgba(255,255,255,.06);border:2px solid "
                    "#f2c14e;border-radius:16px;padding:2rem;width:min(24rem,90vw);text-align:"
                    "center;box-shadow:0 0 40px rgba(242,193,78,.25)'><div "
                    "style='color:#f2c14e;font-size:2.5rem'>∫</div><h1 style='color:#f2c14e'>Senha "
                    "redefinida!</h1><p>Ja pode fazer login com a nova senha.</p><p><a href='/' "
                    "style='color:#f2c14e'>Voltar a pagina inicial</a></p></main></body></html>");
            } else if (ok) {
                sendall(c,
                        "HTTP/1.1 400 Bad Request\r\nContent-Type: text/html; "
                        "charset=utf-8\r\n\r\n<!doctype html><html lang=pt-BR><head><meta "
                        "charset=utf-8><meta name=viewport "
                        "content='width=device-width,initial-scale=1'><title>Redefinir "
                        "senha</title></head><body "
                        "style='margin:0;min-height:100vh;display:flex;align-items:center;justify-"
                        "content:center;background:linear-gradient(160deg,#0b2a3a,#0f2027);color:#"
                        "fff;font-family:Georgia,serif'><main style='border:2px solid "
                        "#f2c14e;border-radius:16px;padding:2rem;width:min(24rem,90vw);text-align:"
                        "center'><h1 style='color:#f2c14e'>As senhas nao conferem</h1><p>Digite a "
                        "mesma senha nos dois campos (minimo 4 caracteres) e tente de novo com o "
                        "mesmo link.</p><p><a href='javascript:history.back()' "
                        "style='color:#f2c14e'>Voltar</a></p></main></body></html>");
            } else
                sendall(
                    c,
                    "HTTP/1.1 400 Bad Request\r\nContent-Type: text/html; "
                    "charset=utf-8\r\n\r\n<!doctype html><html lang=pt-BR><head><meta "
                    "charset=utf-8><meta name=viewport "
                    "content='width=device-width,initial-scale=1'><title>Redefinir "
                    "senha</title></head><body "
                    "style='margin:0;min-height:100vh;display:flex;align-items:center;justify-"
                    "content:center;background:linear-gradient(160deg,#0b2a3a,#0f2027);color:#fff;"
                    "font-family:Georgia,serif'><main "
                    "style='background:rgba(255,255,255,.06);border:2px solid "
                    "#f2c14e;border-radius:16px;padding:2rem;width:min(24rem,90vw);text-align:"
                    "center;box-shadow:0 0 40px rgba(242,193,78,.25)'><div "
                    "style='color:#f2c14e;font-size:2.5rem'>∫</div><h1 style='color:#f2c14e'>Nao "
                    "foi possivel redefinir</h1><p>Token invalido ou expirado. Solicite um novo "
                    "link em Redefinir senha e confira a caixa de entrada e o lixo "
                    "eletronico/junk/spam.</p><p><a href='/' style='color:#f2c14e'>Voltar a pagina "
                    "inicial</a></p></main></body></html>");
        } else if (strstr(buf, "/redefinir-senha")) {
            char page[4096];
            if (!token[0])
                param(buf, "t", token, sizeof token);
            if (!email[0] && token[0])
                tok_email(token, "redefinir", email, sizeof email);
            snprintf(
                page, sizeof page,
                "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n\r\n<!doctype "
                "html><html lang=pt-BR><head><meta charset=utf-8><meta name=viewport "
                "content='width=device-width,initial-scale=1'><title>Redefinir "
                "senha</title></head><body "
                "style='margin:0;min-height:100vh;display:flex;align-items:center;justify-content:"
                "center;background:linear-gradient(160deg,#0b2a3a,#0f2027);color:#fff;font-family:"
                "Georgia,serif'><main style='background:rgba(255,255,255,.06);border:2px solid "
                "#f2c14e;border-radius:16px;padding:2rem;width:min(24rem,90vw);text-align:center;"
                "box-shadow:0 0 40px rgba(242,193,78,.25)'><div "
                "style='color:#f2c14e;font-size:2.5rem'>∫</div><h1 style='color:#f2c14e'>Redefinir "
                "senha</h1><form method=POST action=/redefinir-senha><input type=hidden name=email "
                "value=%s><input type=hidden name=token value=%s><label "
                "style='display:block;text-align:left;margin:1rem 0'>Nova senha<input "
                "type=password name=senha required "
                "style='display:block;width:100%%;box-sizing:border-box;margin-top:.4rem;padding:."
                "7rem;border-radius:8px;border:1px solid #f2c14e;font-size:1rem'></label><label "
                "style='display:block;text-align:left;margin:1rem 0'>Confirmar nova senha<input "
                "type=password name=confirma required "
                "style='display:block;width:100%%;box-sizing:border-box;margin-top:.4rem;padding:."
                "7rem;border-radius:8px;border:1px solid #f2c14e;font-size:1rem'></label><button "
                "style='background:#f2c14e;color:#0f2027;border:0;border-radius:8px;padding:.7rem "
                "2rem;font-weight:bold;cursor:pointer'>Salvar nova "
                "senha</button></form></"
                "main><script>document.querySelectorAll('input[type=password]').forEach(function(i)"
                "{var "
                "b=document.createElement('button');b.type='button';b.textContent='👁';b."
                "setAttribute('aria-label','Mostrar "
                "senha');b.style.cssText='min-width:44px;min-height:44px;margin-top:.4rem;cursor:"
                "pointer';b.onclick=function(){var "
                "m=i.type==='password';i.type=m?'text':'password';b.setAttribute('aria-label',m?'"
                "Ocultar senha':'Mostrar senha')};i.after(b)})</script></body></html>\n",
                email, token);
            sendall(c, page);
        } else if (strstr(buf, "/redefinir") && valido(email)) {
            char tok[33];
            for (int i = 0; i < 32; i++)
                tok[i] = "0123456789abcdef"[rand() % 16];
            tok[32] = 0;
            tok_put(email, tok, "redefinir");
            char cmd[2048];
            snprintf(cmd, sizeof cmd,
                     "printf 'Subject: Redefinir senha\n\nRedefina sua senha pelo link (valido por "
                     "24 horas, uso unico): %s/r?t=%s\nConfira tambem o lixo "
                     "eletronico/junk/spam.\n' | ssmtp '%s'",
                     base, tok, email);
            system(cmd);
            sendall(c, "HTTP/1.1 200 OK\r\nContent-Type: text/plain; "
                       "charset=utf-8\r\nAccess-Control-Allow-Origin: *\r\n\r\nConfira sua caixa "
                       "de entrada e tambem o lixo eletronico/junk/spam.\n");
        } else if (strstr(buf, "/eu") || strstr(buf, "/logout")) {
            char tok[128] = {0};
            char *ck = strstr(buf, "sessao=");
            if (ck)
                sscanf(ck + 7, "%127[^; \r\n]", tok);
            char q[1024];
            if (strstr(buf, "/logout")) {
                snprintf(q, sizeof q, "DELETE FROM sessoes WHERE token_hash=md5('%s')", tok);
                char tmp[8];
                sql(q, tmp, sizeof tmp);
                sendall(
                    c,
                    "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nSet-Cookie: sessao=; Path=/; "
                    "HttpOnly; SameSite=Lax; Max-Age=0\r\nConnection: close\r\n\r\nlogout ok\n");
            } else {
                snprintf(q, sizeof q,
                         "SELECT c.chave,COALESCE(c.nome,'-'),COALESCE(c.casa,'-') FROM sessoes s "
                         "JOIN cadastros c ON c.chave=s.chave WHERE s.token_hash=md5('%s') AND "
                         "s.expira_em>now() AND c.status='confirmado'",
                         tok);
                char row[512] = {0};
                sql(q, row, sizeof row);
                if (row[0]) {
                    char resp[1024];
                    snprintf(resp, sizeof resp,
                             "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nConnection: "
                             "close\r\n\r\n%s\n",
                             row);
                    sendall(c, resp);
                } else
                    sendall(c, "HTTP/1.1 401 Unauthorized\r\nContent-Type: "
                               "text/plain\r\nConnection: close\r\n\r\nsem sessao\n");
            }
        } else if (strstr(buf, "/perfil") || strstr(buf, "/confirmar-troca") ||
                   strstr(buf, "/solicitar-exclusao") || strstr(buf, "/admin/")) {
            char p_tok[128] = {0};
            char *ck = strstr(buf, "sessao=");
            if (ck)
                sscanf(ck + 7, "%127[^; \r\n]", p_tok);
            char p_chave[64] = {0};
            char q[4096];
            snprintf(q, sizeof q,
                     "SELECT s.chave FROM sessoes s JOIN cadastros c ON c.chave=s.chave WHERE "
                     "s.token_hash=md5(%c%s%c) AND s.expira_em>now() AND c.status=%cconfirmado%c",
                     39, p_tok, 39, 39, 39);
            sql(q, p_chave, sizeof p_chave);
            if (strstr(buf, "/confirmar-troca")) {
                char em[256] = {0}, tk[128] = {0};
                param(buf, "email", em, sizeof em);
                param(buf, "token", tk, sizeof tk);
                lower(em);
                if (tok_ok(em, tk, "trocar-email")) {
                    char ee[512];
                    esc(em, ee, sizeof ee);
                    snprintf(q, sizeof q,
                             "UPDATE cadastros SET email=email_pendente,email_pendente=NULL WHERE "
                             "email_pendente=%c%s%c AND status<>%cremovido%c",
                             39, ee, 39, 39, 39);
                    char tmp[64];
                    sql(q, tmp, sizeof tmp);
                    tok_del(em, "trocar-email");
                    backup_sync();
                    resp_txt(c, 200, "E-mail confirmado!\n");
                } else
                    resp_txt(c, 400, "Token invalido ou expirado.\n");
            } else if (!p_chave[0]) {
                resp_txt(c, 401, "sem sessao\n");
            } else if (strstr(buf, "/perfil") && !strstr(buf, "POST /perfil")) {
                char row[2048] = {0};
                snprintf(q, sizeof q,
                         "SELECT "
                         "COALESCE(nome,%c-%c),COALESCE(sobrenome,%c-%c),COALESCE(idade,%c-%c),"
                         "COALESCE(email,%c-%c),COALESCE(telefone,%c-%c),COALESCE(casa,%c-%c),CASE "
                         "WHEN chave=%c0001-a%c THEN 1 ELSE 0 END,CASE WHEN exclusao_solicitada_em "
                         "IS NULL THEN 0 ELSE 1 END,COALESCE(email_pendente,%c-%c) FROM cadastros "
                         "WHERE chave=%c%s%c",
                         39, 39, 39, 39, 39, 39, 39, 39, 39, 39, 39, 39, 39, 39, 39, 39, 39,
                         p_chave, 39);
                sql(q, row, sizeof row);
                char body[2200];
                snprintf(body, sizeof body, "%s\n", row);
                resp_txt(c, row[0] ? 200 : 404, body);
            } else if (strstr(buf, "POST /perfil")) {
                char nome[128] = {0}, sob[128] = {0}, idade[16] = {0}, email[256] = {0},
                     tel[64] = {0}, casa[32] = {0};
                param(buf, "nome", nome, sizeof nome);
                param(buf, "sobrenome", sob, sizeof sob);
                param(buf, "idade", idade, sizeof idade);
                param(buf, "email", email, sizeof email);
                param(buf, "telefone", tel, sizeof tel);
                param(buf, "casa", casa, sizeof casa);
                lower(email);
                digits(tel);
                if (strlen(tel) >= 12 && tel[0] == 53 && tel[1] == 53)
                    memmove(tel, tel + 2, strlen(tel + 2) + 1);
                int casa_ok = !strcmp(casa, "Grifinoria") || !strcmp(casa, "Sonserina") ||
                              !strcmp(casa, "Corvinal") || !strcmp(casa, "Lufa-Lufa");
                if (!nome[0] || !idade[0] || strlen(tel) < 8 || !strchr(email, 64) || !casa_ok) {
                    resp_txt(c, 400, "dados invalidos\n");
                } else {
                    char en[256], es[256], ei[32], ee[512], et[128], ec[64];
                    esc(nome, en, sizeof en);
                    esc(sob, es, sizeof es);
                    esc(idade, ei, sizeof ei);
                    esc(email, ee, sizeof ee);
                    esc(tel, et, sizeof et);
                    esc(casa, ec, sizeof ec);
                    char dup[64] = {0};
                    snprintf(
                        q, sizeof q,
                        "SELECT chave FROM cadastros WHERE status<>%cremovido%c AND chave<>%c%s%c "
                        "AND (telefone=%c%s%c OR email=%c%s%c OR email_pendente=%c%s%c) LIMIT 1",
                        39, 39, 39, p_chave, 39, 39, et, 39, 39, ee, 39, 39, ee, 39);
                    sql(q, dup, sizeof dup);
                    if (dup[0]) {
                        resp_txt(c, 409, "email ou telefone ja cadastrado\n");
                    } else {
                        char atual[256] = {0};
                        snprintf(q, sizeof q, "SELECT email FROM cadastros WHERE chave=%c%s%c", 39,
                                 p_chave, 39);
                        sql(q, atual, sizeof atual);
                        int troca = strcmp(atual, email) != 0;
                        snprintf(q, sizeof q,
                                 "UPDATE cadastros SET "
                                 "nome=%c%s%c,sobrenome=%c%s%c,idade=%c%s%c,telefone=%c%s%c,casa=%"
                                 "c%s%c,email_pendente=%s WHERE chave=%c%s%c",
                                 39, en, 39, 39, es, 39, 39, ei, 39, 39, et, 39, 39, ec, 39,
                                 troca ? "email_pendente" : "NULL", 39, p_chave, 39);
                        if (troca) {
                            char pend[600];
                            snprintf(pend, sizeof pend, "%c%s%c", 39, ee, 39);
                            snprintf(q, sizeof q,
                                     "UPDATE cadastros SET "
                                     "nome=%c%s%c,sobrenome=%c%s%c,idade=%c%s%c,telefone=%c%s%c,"
                                     "casa=%c%s%c,email_pendente=%s WHERE chave=%c%s%c",
                                     39, en, 39, 39, es, 39, 39, ei, 39, 39, et, 39, 39, ec, 39,
                                     pend, 39, p_chave, 39);
                        }
                        char tmp[64];
                        sql(q, tmp, sizeof tmp);
                        backup_sync();
                        if (troca) {
                            char token[65] = {0};
                            FILE *ur = fopen("/dev/urandom", "rb");
                            unsigned char rb[32] = {0};
                            if (ur) {
                                fread(rb, 1, 32, ur);
                                fclose(ur);
                            }
                            for (int i = 0; i < 32; i++)
                                sprintf(token + i * 2, "%02x", rb[i]);
                            tok_put(email, token, "trocar-email");
                            char cmd[4096];
                            snprintf(cmd, sizeof cmd,
                                     "printf %cTo: %%s\\nSubject: Confirmar novo e-mail - "
                                     "Matematica\\nContent-Type: text/plain; "
                                     "charset=utf-8\\n\\nConfirme o novo e-mail: "
                                     "%%s/confirmar-troca?email=%%s&token=%%s\\nConfira tambem "
                                     "lixo eletronico/junk/spam.\\n%c | ssmtp %%s",
                                     39, email, getenv("BASE_URL") ? getenv("BASE_URL") : "", email,
                                     token, 39, email);
                            system(cmd);
                            resp_txt(c, 200, "perfil atualizado; confirme o novo e-mail\n");
                        } else
                            resp_txt(c, 200, "perfil atualizado\n");
                    }
                }
            } else if (strstr(buf, "/solicitar-exclusao")) {
                if (!strstr(buf, "POST /solicitar-exclusao")) {
                    resp_txt(c, 400, "metodo invalido\n");
                } else {
                    snprintf(q, sizeof q,
                             "UPDATE cadastros SET "
                             "exclusao_solicitada_em=COALESCE(exclusao_solicitada_em,now()) WHERE "
                             "chave=%c%s%c",
                             39, p_chave, 39);
                    char tmp[64];
                    sql(q, tmp, sizeof tmp);
                    resp_txt(c, 200, "exclusao solicitada\n");
                }
            } else if (strstr(buf, "/admin/")) {
                if (strcmp(p_chave, "0001-a")) {
                    resp_txt(c, 403, "somente admin\n");
                } else if (strstr(buf, "/admin/usuarios")) {
                    char rows[10000] = {0};
                    snprintf(q, sizeof q,
                             "SELECT "
                             "chave,COALESCE(nome,%c-%c),COALESCE(sobrenome,%c-%c),COALESCE(email,%"
                             "c-%c),COALESCE(telefone,%c-%c),COALESCE(casa,%c-%c),status,CASE WHEN "
                             "exclusao_solicitada_em IS NULL THEN 0 ELSE 1 END FROM cadastros "
                             "ORDER BY chave",
                             39, 39, 39, 39, 39, 39, 39, 39, 39, 39);
                    sqlall(q, rows, sizeof rows);
                    resp_txt(c, 200, rows);
                } else if (strstr(buf, "/admin/acao") && !strncmp(buf, "POST", 4)) {
                    char chave[32] = {0}, acao[32] = {0};
                    param(buf, "chave", chave, 31);
                    param(buf, "acao", acao, 31);
                    char q[1400], out[512] = {0};
                    snprintf(q, sizeof q,
                             "SELECT coalesce(email,\x27\x27),coalesce(telefone,\x27\x27) FROM "
                             "cadastros WHERE chave=\x27%s\x27",
                             escv(chave));
                    sql(q, out, 511);
                    if (!out[0])
                        resp_txt(c, 404, "usuario nao encontrado");
                    else {
                        char email[128] = {0}, tel[64] = {0};
                        sscanf(out, "%127[^|]|%63s", email, tel);
                        char aud[256];
                        snprintf(
                            aud, sizeof aud,
                            "INSERT INTO historico_cadastros(chave,acao,retencao_ate) "
                            "VALUES(\x27%s\x27,\x27admin-%s\x27,now()+interval \x275 years\x27)",
                            escv(chave), escv(acao));
                        if (!strcmp(acao, "desbloquear")) {
                            snprintf(q, sizeof q,
                                     "DELETE FROM tentativas WHERE identificador "
                                     "IN(\x27%s\x27,\x27%s\x27,\x27%s\x27)",
                                     escv(email), escv(tel), escv(chave));
                            sql(q, NULL, 0);
                            sql(aud, NULL, 0);
                            resp_txt(c, 200, "rate limit desbloqueado");
                        } else if (!strcmp(acao, "confirmar")) {
                            snprintf(q, sizeof q,
                                     "UPDATE cadastros SET "
                                     "email=coalesce(email_pendente,email),email_pendente=NULL,"
                                     "status=\x27confirmado\x27 WHERE chave=\x27%s\x27",
                                     escv(chave));
                            sql(q, NULL, 0);
                            sql(aud, NULL, 0);
                            backup_sync();
                            resp_txt(c, 200, "email confirmado");
                        } else if (!strcmp(acao, "reativar")) {
                            snprintf(q, sizeof q,
                                     "UPDATE cadastros SET "
                                     "status=\x27confirmado\x27,deleted_at=NULL,retencao_ate=NULL,"
                                     "exclusao_solicitada_em=NULL WHERE chave=\x27%s\x27",
                                     escv(chave));
                            sql(q, NULL, 0);
                            sql(aud, NULL, 0);
                            backup_sync();
                            resp_txt(c, 200, "usuario reativado");
                        } else if (!strcmp(acao, "reset")) {
                            char tok[33];
                            for (int i = 0; i < 32; i++)
                                tok[i] = "0123456789abcdef"[rand() % 16];
                            tok[32] = 0;
                            tok_put(email, tok, "redefinir");
                            char cmd[2048];
                            snprintf(
                                cmd, sizeof cmd,
                                "printf \x27Subject: Redefinir senha\\n\\nRedefina sua senha pelo "
                                "link (valido por 24 horas, uso unico): %s/r?t=%s\\nConfira tambem "
                                "o lixo eletronico/junk/spam.\\n\x27 | ssmtp \x27%s\x27",
                                base, tok, email);
                            system(cmd);
                            sql(aud, NULL, 0);
                            resp_txt(c, 200, "link de redefinicao enviado");
                        } else if (!strcmp(acao, "editar")) {
                            char nome[64] = {0}, sob[96] = {0}, idade[16] = {0}, em[128] = {0},
                                 te[64] = {0}, casa[32] = {0};
                            param(buf, "nome", nome, 63);
                            param(buf, "sobrenome", sob, 95);
                            param(buf, "idade", idade, 15);
                            param(buf, "email", em, 127);
                            param(buf, "telefone", te, 63);
                            param(buf, "casa", casa, 31);
                            lower(em);
                            digits(te);
                            if (!strcmp(chave, "0001-a") && strcmp(em, email))
                                resp_txt(c, 403, "email do admin protegido");
                            else if (!nome[0] || !strstr(em, "@escola.pr.gov.br") ||
                                     strlen(te) < 8 ||
                                     (strcmp(casa, "Grifinoria") && strcmp(casa, "Sonserina") &&
                                      strcmp(casa, "Corvinal") && strcmp(casa, "Lufa-Lufa") &&
                                      strcmp(casa, "-")))
                                resp_txt(c, 400, "dados invalidos");
                            else {
                                char dup[128] = {0};
                                snprintf(
                                    q, sizeof q,
                                    "SELECT chave FROM cadastros WHERE chave<>\x27%s\x27 AND "
                                    "status<>\x27removido\x27 AND (email=\x27%s\x27 OR "
                                    "telefone=\x27%s\x27 OR email_pendente=\x27%s\x27) LIMIT 1",
                                    escv(chave), escv(em), escv(te), escv(em));
                                sql(q, dup, 127);
                                if (dup[0])
                                    resp_txt(c, 409, "email ou telefone ja cadastrado");
                                else {
                                    snprintf(q, sizeof q,
                                             "UPDATE cadastros SET "
                                             "nome=\x27%s\x27,sobrenome=\x27%s\x27,idade=\x27%"
                                             "s\x27,email=\x27%s\x27,telefone=\x27%s\x27,casa=\x27%"
                                             "s\x27 WHERE chave=\x27%s\x27",
                                             escv(nome), escv(sob), escv(idade), escv(em), escv(te),
                                             escv(casa), escv(chave));
                                    sql(q, NULL, 0);
                                    sql(aud, NULL, 0);
                                    backup_sync();
                                    resp_txt(c, 200, "usuario atualizado");
                                }
                            }
                        } else
                            resp_txt(c, 400, "acao desconhecida");
                    }
                } else if (strstr(buf, "POST /admin/excluir")) {
                    char alvo[64] = {0};
                    param(buf, "chave", alvo, sizeof alvo);
                    if (!strcmp(alvo, "0001-a")) {
                        resp_txt(c, 403, "admin nao pode ser excluido\n");
                    } else {
                        char ea[128];
                        esc(alvo, ea, sizeof ea);
                        char ok[64] = {0};
                        snprintf(q, sizeof q,
                                 "SELECT chave FROM cadastros WHERE chave=%c%s%c AND "
                                 "exclusao_solicitada_em IS NOT NULL AND status<>%cremovido%c",
                                 39, ea, 39, 39, 39);
                        sql(q, ok, sizeof ok);
                        if (!ok[0]) {
                            resp_txt(c, 400, "sem solicitacao de exclusao\n");
                        } else {
                            snprintf(
                                q, sizeof q,
                                "UPDATE cadastros SET "
                                "status=%cremovido%c,deleted_at=now(),retencao_ate=now()+interval "
                                "%c5 years%c WHERE chave=%c%s%c;DELETE FROM sessoes WHERE "
                                "chave=%c%s%c;INSERT INTO historico_cadastros(chave,acao) "
                                "VALUES(%c%s%c,%caprovada-exclusao-admin%c)",
                                39, 39, 39, 39, 39, ea, 39, 39, ea, 39, 39, ea, 39, 39, 39);
                            char tmp[64];
                            sql(q, tmp, sizeof tmp);
                            backup_sync();
                            resp_txt(c, 200, "exclusao aprovada\n");
                        }
                    }
                } else
                    resp_txt(c, 404, "nao encontrado\n");
            } else
                resp_txt(c, 404, "nao encontrado\n");
        } else if (strstr(buf, "/atualizar") || strstr(buf, "/remover")) {
            char nome[128], sob[128], idade[16], novoemail[256], novotel[64], conf[16],
                chave[64] = {0}, ei[512], et[128], q[4096], row[1024], status[64], hash[512],
                tel[64];
            param(buf, "nome", nome, sizeof nome);
            param(buf, "sobrenome", sob, sizeof sob);
            param(buf, "idade", idade, sizeof idade);
            param(buf, "email", novoemail, sizeof novoemail);
            for (char *q = novoemail; *q; q++)
                *q = tolower(*q);
            param(buf, "telefone", novotel, sizeof novotel);
            digits(novotel);
            param(buf, "confirmar", conf, sizeof conf);
            lower(id);
            strncpy(tel, id, sizeof tel - 1);
            digits(tel);
            esc(id, ei, sizeof ei);
            esc(tel, et, sizeof et);
            snprintf(q, sizeof q,
                     "SELECT chave,status,COALESCE(senha_hash,'') FROM cadastros WHERE (email='%s' "
                     "OR telefone='%s') AND status='confirmado' ORDER BY (status='confirmado') "
                     "DESC LIMIT 1",
                     ei, et);
            sql(q, row, sizeof row);
            status[0] = hash[0] = 0;
            sscanf(row, "%63[^|]|%127[^|]|%63[^|]|%63[^|]|%511s", chave2, nome2, casa2, status,
                   hash);
            char salt2[64] = {0};
            int nd = 0;
            for (int i = 0; hash[i] && i < 63; i++) {
                salt2[i] = hash[i];
                if (hash[i] == '$' && ++nd == 3)
                    break;
            }
            struct crypt_data cd = {0};
            char *h = hash[0] ? crypt_r(senha, salt2, &cd) : 0;
            if (!h || strcmp(h, hash)) {
                sendall(c, "HTTP/1.1 401 Unauthorized\r\nContent-Type: text/plain; "
                           "charset=utf-8\r\n\r\ncredenciais invalidas\n");
            } else if (strstr(buf, "/remover") && strcmp(conf, "SIM")) {
                sendall(c, "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain; "
                           "charset=utf-8\r\n\r\nconfirme com confirmar=SIM\n");
            } else {
                char en[512], es[512], ee2[512], et2[128], ek[128];
                esc(nome, en, sizeof en);
                esc(sob, es, sizeof es);
                esc(novoemail, ee2, sizeof ee2);
                esc(novotel, et2, sizeof et2);
                esc(chave, ek, sizeof ek);
                int dup = 0;
                if (strstr(buf, "/atualizar")) {
                    snprintf(
                        q, sizeof q,
                        "SELECT count(*) FROM cadastros WHERE chave<>'%s' AND status<>'removido' "
                        "AND ((email='%s' AND '%s'<>'') OR (telefone='%s' AND '%s'<>''))",
                        ek, ee2, ee2, et2, et2);
                    sql(q, row, sizeof row);
                    dup = atoi(row);
                }
                if (dup) {
                    sendall(c, "HTTP/1.1 409 Conflict\r\nContent-Type: text/plain; "
                               "charset=utf-8\r\n\r\nemail ou telefone ja cadastrado\n");
                } else {
                    if (strstr(buf, "/remover"))
                        snprintf(q, sizeof q,
                                 "UPDATE cadastros SET status='removido',deleted_at=now() WHERE "
                                 "chave='%s';INSERT INTO historico_cadastros(chave,acao) "
                                 "VALUES('%s','removido')",
                                 ek, ek);
                    else
                        snprintf(q, sizeof q,
                                 "UPDATE cadastros SET nome=CASE WHEN '%s'='' THEN nome ELSE '%s' "
                                 "END,sobrenome=CASE WHEN '%s'='' THEN sobrenome ELSE '%s' "
                                 "END,idade=CASE WHEN '%s'='' THEN idade ELSE '%s' END,email=CASE "
                                 "WHEN '%s'='' THEN email ELSE '%s' END,telefone=CASE WHEN '%s'='' "
                                 "THEN telefone ELSE '%s' END WHERE chave='%s'",
                                 en, en, es, es, idade, idade, ee2, ee2, et2, et2, ek);
                    sql(q, row, sizeof row);
                    snprintf(q, sizeof q,
                             "SELECT "
                             "chave||chr(9)||COALESCE(nome,'')||chr(9)||COALESCE(sobrenome,'')||"
                             "chr(9)||COALESCE(idade,'')||chr(9)||COALESCE(email,'')||chr(9)||"
                             "COALESCE(telefone,'')||chr(9)||COALESCE(senha_hash,'')||chr(9)||"
                             "status FROM cadastros WHERE chave='%s'",
                             ek);
                    sql(q, row, sizeof row);
                    FILE *bf = fopen("/dados/cadastros.txt", "r");
                    char lines[512][1024];
                    int n = 0;
                    if (bf) {
                        while (n < 512 && fgets(lines[n], 1024, bf)) {
                            lines[n][strcspn(lines[n], "\n")] = 0;
                            n++;
                        }
                        fclose(bf);
                    }
                    bf = fopen("/dados/cadastros.txt", "w");
                    if (bf) {
                        int done = 0;
                        for (int i = 0; i < n; i++) {
                            if (!strncmp(lines[i], chave, strlen(chave)) &&
                                lines[i][strlen(chave)] == '\t') {
                                if (!strstr(buf, "/remover"))
                                    fprintf(bf, "%s\n", row);
                                done = 1;
                            } else
                                fprintf(bf, "%s\n", lines[i]);
                        }
                        if (!done && !strstr(buf, "/remover"))
                            fprintf(bf, "%s\n", row);
                        fclose(bf);
                    }
                    sendall(c, strstr(buf, "/remover")
                                   ? "HTTP/1.1 200 OK\r\nContent-Type: text/plain; "
                                     "charset=utf-8\r\n\r\ncadastro removido\n"
                                   : "HTTP/1.1 200 OK\r\nContent-Type: text/plain; "
                                     "charset=utf-8\r\n\r\ncadastro atualizado\n");
                }
            }
        } else if (strstr(buf, "/login")) {
            char tel[256];
            strncpy(tel, id, sizeof tel - 1);
            tel[sizeof tel - 1] = 0;
            lower(id);
            digits(tel);
            char ei[512], et[512], q[1024], row[1024];
            esc(id, ei, sizeof ei);
            esc(tel, et, sizeof et);
            snprintf(
                q, sizeof q,
                "SELECT chave,COALESCE(nome,'-'),COALESCE(casa,'-'),status,COALESCE(senha_hash,'') "
                "FROM cadastros WHERE email='%s' OR telefone='%s' LIMIT 1",
                ei, et);
            sql(q, row, sizeof row);
            char status[64] = {0}, hash[512] = {0};
            sscanf(row, "%63[^|]|%127[^|]|%63[^|]|%63[^|]|%511s", chave2, nome2, casa2, status,
                   hash);
            struct crypt_data cd = {0};
            char salt2[64] = {0};
            int nd = 0;
            for (int i = 0; hash[i] && i < 63; i++) {
                salt2[i] = hash[i];
                if (hash[i] == '$' && ++nd == 3)
                    break;
            }
            char *h = hash[0] ? crypt_r(senha, salt2, &cd) : 0;
            if (h && !strcmp(h, hash) && !strncmp(status, "confirmado", 10)) {
                char tok[65] = {0};
                FILE *ur = fopen("/dev/urandom", "rb");
                unsigned char rb[32] = {0};
                if (ur) {
                    fread(rb, 1, 32, ur);
                    fclose(ur);
                }
                for (int i = 0; i < 32; i++)
                    sprintf(tok + i * 2, "%02x", rb[i]);
                char lem[8] = {0};
                param(buf, "lembrar", lem, sizeof lem);
                int dias = lem[0] == '1';
                char q[1024], tmp[8];
                snprintf(q, sizeof q,
                         "INSERT INTO sessoes(token_hash,chave,expira_em) "
                         "VALUES(md5('%s'),'%s',now()+interval '%s') ON CONFLICT(token_hash) DO "
                         "UPDATE SET chave=EXCLUDED.chave,expira_em=EXCLUDED.expira_em",
                         tok, chave2, dias ? "30 days" : "12 hours");
                sql(q, tmp, sizeof tmp);
                char resp[1400];
                snprintf(
                    resp, sizeof resp,
                    "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nSet-Cookie: sessao=%s; Path=/; "
                    "HttpOnly; SameSite=Lax%s\r\nConnection: close\r\n\r\nlogin ok\t%s\t%s\t%s\n",
                    tok, dias ? "; Max-Age=2592000" : "", chave2, nome2, casa2);
                sendall(c, resp);
            } else if (h && !strcmp(h, hash))
                sendall(c, "HTTP/1.1 403 Forbidden\r\nContent-Type: text/plain; "
                           "charset=utf-8\r\nAccess-Control-Allow-Origin: *\r\n\r\nemail nao "
                           "confirmado\n");
            else
                sendall(c, "HTTP/1.1 401 Unauthorized\r\nContent-Type: text/plain; "
                           "charset=utf-8\r\nAccess-Control-Allow-Origin: *\r\n\r\ncredenciais "
                           "invalidas\n");
        } else if (strstr(buf, "/confirmar") && valido(email) && token[0]) {
            int ok = tok_ok(email, token, "confirmar");
            if (ok) {
                tok_del(email, "confirmar");
                char ee[512], q[1024], row[64];
                esc(email, ee, sizeof ee);
                snprintf(q, sizeof q, "UPDATE cadastros SET status='confirmado' WHERE email='%s'",
                         ee);
                sql(q, row, sizeof row);
                {
                    FILE *bf = fopen("/dados/cadastros.txt", "r");
                    char lines[512][1024];
                    int n = 0;
                    if (bf) {
                        while (n < 512 && fgets(lines[n], 1024, bf)) {
                            lines[n][strcspn(lines[n], "\n")] = 0;
                            n++;
                        }
                        fclose(bf);
                    }
                    bf = fopen("/dados/cadastros.txt", "w");
                    if (bf) {
                        for (int i = 0; i < n; i++) {
                            char *tab = strrchr(lines[i], '\t');
                            char *em = strstr(lines[i], email);
                            if (tab && em && em < tab)
                                fprintf(bf, "%.*s\tconfirmado\n", (int)(tab - lines[i]), lines[i]);
                            else
                                fprintf(bf, "%s\n", lines[i]);
                        }
                        fclose(bf);
                    }
                }
                char casa[64] = "-";
                snprintf(q, sizeof q, "SELECT COALESCE(casa,'-') FROM cadastros WHERE email='%s'",
                         ee);
                sql(q, casa, sizeof casa);
                const char *cor1 = "#0b2a3a", *cor2 = "#f2c14e";
                if (!strcmp(casa, "Grifinoria")) {
                    cor1 = "#740001";
                    cor2 = "#d3a625";
                } else if (!strcmp(casa, "Sonserina")) {
                    cor1 = "#1a472a";
                    cor2 = "#aaaaaa";
                } else if (!strcmp(casa, "Corvinal")) {
                    cor1 = "#0e1a40";
                    cor2 = "#946b2d";
                } else if (!strcmp(casa, "Lufa-Lufa")) {
                    cor1 = "#ecb939";
                    cor2 = "#000000";
                }
                char pagina[4096];
                snprintf(pagina, sizeof pagina,
                         "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n\r\n"
                         "<!doctype html><html lang=pt-BR><head><meta charset=utf-8>"
                         "<meta name=viewport content='width=device-width,initial-scale=1'>"
                         "<meta http-equiv=refresh content='3;url=/'>"
                         "<title>E-mail confirmado</title><style>"
                         "body{margin:0;min-height:100vh;display:flex;align-items:center;"
                         "justify-content:center;background:radial-gradient(circle at 50%% 35%%,"
                         "#17394a,#0f2027 65%%);color:#fff;font-family:Georgia,serif}"
                         "main{text-align:center;padding:2.5rem;width:min(25rem,90vw)}"
                         ".linha{height:1px;margin:1.4rem auto;width:78%%;background:"
                         "linear-gradient(90deg,transparent,#d3a625,transparent)}"
                         ".escudo{width:92px;height:108px;margin:auto;display:flex;"
                         "align-items:center;justify-content:center;font-size:2.4rem;color:#fff;"
                         "background:linear-gradient(90deg,%s 50%%,%s 50%%);"
                         "clip-path:polygon(50%% 0,100%% 12%%,100%% 62%%,50%% 100%%,0 62%%,0 12%%);"
                         "filter:drop-shadow(0 0 12px rgba(211,166,37,.35))}"
                         "h1{color:#f2c14e;font-weight:normal;letter-spacing:.03em}"
                         ".casa{color:#f2c14e;letter-spacing:.18em;text-transform:uppercase}"
                         "p{line-height:1.6;color:#e8e2d4}</style></head><body><main>"
                         "<div class=linha></div><div class=escudo>+</div>"
                         "<p class=casa>%s</p><h1>E-mail confirmado!</h1>"
                         "<p>Seu cadastro foi confirmado. Ja pode fazer login.</p>"
                         "<p>Voltando em 3 segundos...</p><div class=linha></div>"
                         "</main></body></html>",
                         cor1, cor2, casa);
                sendall(c, pagina);
            } else
                sendall(c, "HTTP/1.1 400 Bad Request\r\nContent-Type: text/plain; "
                           "charset=utf-8\r\n\r\ntoken invalido\n");
        } else if (valido(email)) {
            char code[7];
            snprintf(code, sizeof code, "%06d", rand() % 1000000);
            char tok[33];
            for (int i = 0; i < 32; i++)
                tok[i] = "0123456789abcdef"[rand() % 16];
            tok[32] = 0;
            tok_put(email, tok, "confirmar");
            char cmd[2048];
            snprintf(cmd, sizeof cmd,
                     "printf 'Subject: Confirme seu e-mail\\n\\nSeu codigo: %s\\nConfirme pelo "
                     "link: %s/confirmar?email=%s&token=%s\\n' | ssmtp '%s'",
                     code, base, email, tok, email);
            system(cmd);
            char cmd2[1024];
            snprintf(cmd2, sizeof cmd2,
                     "printf 'Subject: Nova inscricao no site de matematica\\n\\nNovo cadastro: "
                     "%s\\n' | ssmtp '%s'",
                     email, from);
            system(cmd2);
            sendall(c, "HTTP/1.1 200 OK\r\nContent-Type: text/plain; "
                       "charset=utf-8\r\nAccess-Control-Allow-Origin: *\r\n\r\ncodigo enviado\n");
        } else
            sendall(c, "HTTP/1.1 400 Bad Request\r\nAccess-Control-Allow-Origin: *\r\n\r\nemail "
                       "ausente\n");
        close(c);
    }
    return 0;
}
