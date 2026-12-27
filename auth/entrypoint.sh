#!/bin/sh
mkdir -p /etc/ssmtp
cat > /etc/ssmtp/ssmtp.conf <<EOF
root=$SMTP_USER
mailhub=$SMTP_HOST
AuthUser=$SMTP_USER
AuthPass=$SMTP_PASS
UseSTARTTLS=YES
FromLineOverride=YES
EOF
chmod 600 /etc/ssmtp/ssmtp.conf
exec /app/auth
