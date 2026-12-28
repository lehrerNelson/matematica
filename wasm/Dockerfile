FROM alpine AS build
RUN apk add --no-cache clang lld gcc musl-dev
WORKDIR /src
COPY main.c server.c index.html favicon.png ./
RUN clang --target=wasm32 -O2 -nostdlib -Wl,--no-entry -Wl,--export-all -o main.wasm main.c && gcc -O2 -o server server.c
FROM alpine
WORKDIR /srv
COPY --from=build /src/server /srv/server
COPY --from=build /src/main.wasm /srv/main.wasm
COPY --from=build /src/index.html /srv/index.html
COPY --from=build /src/favicon.png /srv/favicon.png
USER nobody
CMD ["/srv/server"]
