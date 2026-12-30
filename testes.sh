#!/bin/sh
curl -s localhost:8000/redefinir?email=teste@escola.pr.gov.br
docker compose logs auth --tail=5 | grep -i ssmtp
