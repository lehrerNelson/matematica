#!/bin/sh
set -eu
alvo=${1:-local}
email=${2:-teste@escola.pr.gov.br}
if [ "$alvo" = azure ]; then
  url="https://professormatematica.northcentralus.cloudapp.azure.com/redefinir?email=$email"
else
  url="http://localhost:8000/redefinir?email=$email"
fi
echo "Teste redefinicao: $alvo $email"
curl -fsS "$url"; echo
if [ "$alvo" = local ]; then
  docker compose logs auth --tail=20 | grep -i ssmtp || echo "SMTP sem erro novo"
fi
for chave in SMTP_USER SMTP_PASS BASE_URL; do
  grep -Eq "^$chave=.+" .env || { echo "FALTA $chave"; exit 1; }
done
git check-ignore -q .env || { echo ".env fora gitignore"; exit 1; }
echo ".env auditado"
