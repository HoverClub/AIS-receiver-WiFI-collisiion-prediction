#!/usr/bin/env bash
set -eu

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"

cd "${ROOT_DIR}"

if [ ! -d .venv ]; then
  echo "Virtual environment not found. Run ./scripts/bootstrap.sh first."
  exit 1
fi

. .venv/bin/activate
pio run -e d1mini_debug
