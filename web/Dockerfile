FROM alpine:3.20
RUN apk add --no-cache gcc musl-dev
COPY server.c /server.c
RUN cc -O2 -o /web /server.c
CMD ["/web"]
