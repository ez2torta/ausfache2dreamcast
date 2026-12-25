#!/bin/bash
# Run the kit's Ghidra harness in the container. Usage: scripts/gh.sh import | script NAME.java [args...]
# Needs tools/boot.bin and tools/ghidra_12.1.2_PUBLIC (docs/kb/tooling.md). Output is filtered to script lines.
set -euo pipefail
cd "$(dirname "$0")/.."
docker/run.sh --memory 3g --cpus 4 -e HOME=/tmp -e JAVA_HOME=/usr/lib/jvm/java-21-openjdk-amd64 -- kit/scripts/ghidra/run.sh "$@" 2>&1 \
  | sed -E '/^    .*ghidra_scripts|HEADLESS Script Paths|^openjdk|^OpenJDK|^INFO  (Loading|Initial|Random|Trust|Starting|Finished|Headless|Opening|REPORT)/d; /^(INFO|WARN) .*(HeadlessAnalyzer|LoggingInit|ClassSearcher|DefaultProject|Ghidra[A-RT-Z]|ServiceManager|AutoImporter)/{/ERROR|Import succeeded|Analysis succeeded/!d}; /UnknownHost|Could not determine local host|^\tat |^\t\.\.\. /d; s/^INFO  [A-Za-z0-9]+\.java> //; s/ *\(GhidraScript\) *$//'
