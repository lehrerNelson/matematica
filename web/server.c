#define _POSIX_C_SOURCE 200809L
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
int main(void) {
    int s = socket(AF_INET, SOCK_STREAM, 0), on = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = INADDR_ANY;
    a.sin_port = htons(8000);
    if (bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 16))
        return 1;
    for (;;) {
        int c = accept(s, NULL, NULL);
        if (c < 0)
            continue;
        char buf[4096] = {0};
        recv(c, buf, sizeof buf - 1, 0);
        FILE *f = fopen("/srv/site/index.html", "rb");
        char *h = "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n\r\n";
        send(c, h, strlen(h), 0);
        if (f) {
            char b[8192];
            size_t n;
            while ((n = fread(b, 1, sizeof b, f)) > 0)
                send(c, b, n, 0);
            fclose(f);
        }
        close(c);
    }
}
