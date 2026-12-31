#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
int main(void) {
    int s = socket(AF_INET, SOCK_STREAM, 0), on = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = INADDR_ANY;
    a.sin_port = htons(8084);
    if (bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 16))
        return 1;
    for (;;) {
        int c = accept(s, NULL, NULL);
        if (c < 0)
            continue;
        struct timeval tv = {5, 0};
        setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
        char buf[4096] = {0};
        if (recv(c, buf, sizeof buf - 1, 0) <= 0 || strncmp(buf, "GET ", 4)) {
            close(c);
            continue;
        }
        int w = strstr(buf, "main.wasm") != NULL;
        int fv = strstr(buf, "favicon.png") != NULL;
        FILE *f = fopen(w ? "/srv/main.wasm" : fv ? "/srv/favicon.png" : "/srv/index.html", "rb");
        if (f) {
            char *h = fv  ? "HTTP/1.1 200 OK\r\nContent-Type: image/png\r\n\r\n"
                      : w ? "HTTP/1.1 200 OK\r\nContent-Type: application/wasm\r\n\r\n"
                          : "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n\r\n";
            send(c, h, strlen(h), MSG_NOSIGNAL);
            char b[8192];
            size_t n;
            while ((n = fread(b, 1, sizeof b, f)) > 0)
                send(c, b, n, MSG_NOSIGNAL);
            fclose(f);
        }
        close(c);
    }
}
