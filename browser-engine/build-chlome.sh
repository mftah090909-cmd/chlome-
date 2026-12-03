#!/usr/bin/env bash
# Build the real CHLOME browser engine derived from OrbisWeb.
# Requires an x86-64 WSL/Linux environment with ps4-kit/OpenOrbis and large build storage.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export WISP="${WISP:-$ROOT}"
export WB="${WB:-$HOME/chlome-browser-build}"

case "${1:-all}" in
  setup)
    bash "$WISP/scripts/setup-tree.sh"
    ;;
  deps)
    bash "$WISP/scripts/build-deps.sh"
    ;;
  mesa)
    bash "$WISP/scripts/build-mesa.sh"
    ;;
  media)
    bash "$WISP/scripts/build-media.sh"
    ;;
  webkit)
    bash "$WISP/scripts/build-webkit.sh"
    bash "$WISP/scripts/pack-webkit.sh"
    ;;
  jit)
    WISP_WEBKIT_JIT=1 bash "$WISP/scripts/build-webkit.sh"
    WISP_WEBKIT_JIT=1 bash "$WISP/scripts/pack-webkit.sh"
    ;;
  package|all)
    WISP_VERSION="${WISP_VERSION:-01.00}" bash "$WISP/app/build.sh"
    ;;
  *)
    echo "usage: $0 {setup|deps|mesa|media|webkit|jit|package|all}" >&2
    exit 2
    ;;
esac
