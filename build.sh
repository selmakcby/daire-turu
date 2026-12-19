#!/usr/bin/env bash
# Derleme: bagimliliksiz, tek komut. Cikti: build/daire-turu
# Derleyici secimi: CXX ortam degiskeni verilmisse o, yoksa c++ / g++ / clang++ (hangisi varsa).
set -euo pipefail
cd "$(dirname "$0")"

if [ -n "${CXX:-}" ]; then
    DERLEYICI="$CXX"
else
    DERLEYICI=""
    for aday in c++ g++ clang++; do
        if command -v "$aday" >/dev/null 2>&1; then
            DERLEYICI="$aday"
            break
        fi
    done
fi
if [ -z "$DERLEYICI" ]; then
    echo "HATA: C++ derleyicisi bulunamadi (c++, g++ ya da clang++ gerekli)." >&2
    echo "  Linux:  sudo apt-get install g++     macOS:  xcode-select --install" >&2
    exit 1
fi

mkdir -p build
echo "derleniyor ($DERLEYICI)..."
"$DERLEYICI" -O2 -std=c++17 -Wall -Wextra -pedantic -Isrc src/*.cpp -o build/daire-turu
echo "derlendi: build/daire-turu"
