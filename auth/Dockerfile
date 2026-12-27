FROM alpine:3.20
RUN apk add --no-cache gcc musl-dev ssmtp postgresql-client
WORKDIR /app
COPY server.c entrypoint.sh ./
RUN cc -O2 -o auth server.c -lcrypt && chmod +x entrypoint.sh
EXPOSE 8081
CMD ["./entrypoint.sh"]
