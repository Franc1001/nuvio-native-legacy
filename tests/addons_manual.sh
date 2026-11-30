#!/bin/bash
# Fork: addons adicionados a mao sobrevivem a sincronizacao. Ver tests/addons_manual.c.
set -eu
cd "$(dirname "$0")/.."
flags=(-O1 -g -Isrc -Itests -ffunction-sections -fdata-sections \
       -Wno-deprecated-declarations -Wno-unused-function -Wno-format-truncation)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
bin="${TMPDIR:-/tmp}/nuvio-addons-manual-tests"
cc "${flags[@]}" src/addons.c src/addonsmanual.c src/watchstate.c src/fontefalha.c src/js.c src/jsw.c \
  src/addonstats.c src/idcanal.c tests/addons_manual.c -o "$bin" -lpthread
saida=$("$bin") || { echo "$saida"; exit 1; }
echo "$saida" | grep -v '^\[addons\]' || true
echo "$saida" | grep -q 'addons_manual: ok'
