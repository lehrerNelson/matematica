FROM alpine:3.20
RUN apk add --no-cache gcc musl-dev ssmtp
WORKDIR /app
COPY server.c .
RUN cc -O2 -o auth server.c
EXPOSE 8081
CMD ["./auth"]
