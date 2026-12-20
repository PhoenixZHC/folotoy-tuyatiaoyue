#!/usr/bin/env bash
set -eu
t="$HOME/.local/opt/toolchain/usr"
if [ -x "$t/bin/gcc" ]; then
 export PATH="$t/bin:$PATH" LD_LIBRARY_PATH="$t/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"
fi
exec gcc -std=c11 -Wall -Wextra -Werror -O2 -Imain "$@"
