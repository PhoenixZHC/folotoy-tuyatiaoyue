#!/usr/bin/env bash
export IDF_PATH="${IDF_PATH:-$HOME/.espressif/esp-idf-v5.5.4}"
if [ -z "${IDF_PYTHON_ENV_PATH:-}" ] && [ -d "$HOME/.espressif/python_env/idf5.5_py3.12_env" ]; then
    export IDF_PYTHON_ENV_PATH="$HOME/.espressif/python_env/idf5.5_py3.12_env"
fi
if [ -d "$HOME/.local/opt/toolchain/usr/bin" ]; then
    export PATH="$HOME/.local/opt/toolchain/usr/bin:$PATH"
    export LD_LIBRARY_PATH="$HOME/.local/opt/toolchain/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-}"
fi
export PATH="${IDF_PYTHON_ENV_PATH:-/usr}/bin:$PATH"
export IDF_COMPONENT_MANAGER=0
source "$IDF_PATH/export.sh" >/dev/null
