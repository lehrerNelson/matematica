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
