#!/bin/bash
# Run a command in the ausfache-dev container, siblings mounted at /w/<repo>.
# AUSF_IMAGE=ausfache-kos selects the Dreamcast toolchain image (docker/Dockerfile.kos).
# Usage: docker/run.sh [docker-run options --] <command...>      e.g. docker/run.sh make -C ../naomi-dc-port-kit test
set -euo pipefail
port="$(cd "$(dirname "$0")/.." && pwd)"; parent="$(dirname "$port")"
opts=()
for a in "$@"; do [ "$a" = "--" ] && { while [ "$1" != "--" ]; do opts+=("$1"); shift; done; shift; break; }; done
mounts=(-v "$port:/w/ausfache2dreamcast")
for r in naomi2dreamcast flycast4naomi2dreamcast senkosp2dreamcast naomi-dc-port-kit cleopatra; do
  [ -d "$parent/$r" ] && mounts+=(-v "$parent/$r:/w/$r")
done
exec docker run --rm -i --init --network none -e PYTHONDONTWRITEBYTECODE=1 "${mounts[@]}" \
  -w /w/ausfache2dreamcast "${opts[@]}" "${AUSF_IMAGE:-ausfache-dev}" "$@"
