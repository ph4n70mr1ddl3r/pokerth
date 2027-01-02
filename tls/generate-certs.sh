#!/usr/bin/env bash
# Generate a self-signed TLS certificate/key for local development.
#
# NEVER commit server.key or server.crt — they are gitignored.
# Real deployments should use certificates from a trusted CA (e.g.
# Let's Encrypt) and point the server at them via POKERTH_TLS_CERT /
# POKERTH_TLS_KEY environment variables.
set -euo pipefail
cd "$(dirname "$0")"

DOMAIN="${POKERTH_TLS_DOMAIN:-pokerth.net}"

if [ -f server.key ] && [ -f server.crt ]; then
    echo "tls/server.key and tls/server.crt already exist - nothing to do."
    exit 0
fi

echo "Generating self-signed certificate for '${DOMAIN}' (365 days)..."
openssl req -x509 -newkey rsa:2048 -sha256 -days 365 -nodes \
    -keyout server.key -out server.crt \
    -subj "/CN=${DOMAIN}" \
    -addext "subjectAltName=DNS:${DOMAIN}"
chmod 600 server.key
echo "Done: tls/server.key, tls/server.crt"
