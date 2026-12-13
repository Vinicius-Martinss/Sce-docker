#!/bin/sh
set -e

DB_TARGET="${DB_PATH:-/app/data/estoque.db}"
mkdir -p "$(dirname "$DB_TARGET")"

if [ ! -f "$DB_TARGET" ] && [ -f /app/seed/estoque.db ]; then
    cp /app/seed/estoque.db "$DB_TARGET"
fi

exec "$@"
