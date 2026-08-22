#!/bin/sh
set -u

project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$project_dir"

compiler=${CXX:-/opt/homebrew/opt/llvm/bin/clang++}

configure() {
  xmake f -c -y --toolchain=clang --sdk=/opt/homebrew/opt/llvm >/dev/null
}

clean_variant() {
  variant=$1
  cp "variants/reader.$variant.cppm" src/reader.cppm
  xmake clean -a >/dev/null 2>&1 || true
  configure
  xmake build -j1 repro
}

printf '%s\n' "Compiler: $($compiler --version | head -n 1)"
printf '%s\n' "1. Clean control build (no exported key method):"
clean_variant no-key
control_status=$?

printf '%s\n' "2. Clean candidate build (exported Result<ByteBuffer> key method):"
clean_variant with-key
candidate_status=$?

printf '%s\n' "3. Incremental transition from no-key to with-key:"
clean_variant no-key
incremental_baseline_status=$?
if [ "$incremental_baseline_status" -eq 0 ]; then
  cp variants/reader.with-key.cppm src/reader.cppm
  xmake build -j1 repro
  incremental_status=$?
else
  incremental_status=$incremental_baseline_status
fi

printf '%s\n' \
  "control=$control_status candidate=$candidate_status incremental=$incremental_status"

if [ "$control_status" -ne 0 ] || [ "$candidate_status" -ne 0 ]; then
  exit 1
fi
