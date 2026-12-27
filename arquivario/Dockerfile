FROM alpine:3.20
RUN apk add --no-cache gcc musl-dev postgresql-client
COPY main.c fila.c /
RUN cc -O2 -o /arquivario /main.c /fila.c -lcrypt
CMD ["/arquivario"]
