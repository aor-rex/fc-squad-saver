#!/usr/bin/env bash
# Build the FC Squad Saver PS4 package (Apollo fork).
#
# Prerequisites are vendored under vendor/:
#   vendor/toolchain/OpenOrbis/PS4Toolchain   OpenOrbis SDK (headers/libs/link.x)
#   vendor/deps/...                          Apollo's dependency sources
#   vendor/deps/openssl11/usr/lib             OpenSSL 1.1 for the .NET PkgTool
#
# Applied local patches (kept in the working trees):
#   - deps Makefiles: removed -munwind-tables (clang 22 cc1 rejects it)
#   - SDK build_rules.mk: AR := ar (llvm-ar not installed)
#   - SDL-PS4: -Wno-declaration-after-statement, SDL_LIBSAMPLERATE OFF,
#     HAVE_LIBSAMPLERATE_H OFF, cmake_minimum_required 3.10
#   - mbedtls config.h:114 MBEDTLS_NO_UDBL_DIVISION
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
export OO_PS4_TOOLCHAIN="$ROOT/vendor/toolchain/OpenOrbis/PS4Toolchain"
export DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1
export LD_LIBRARY_PATH="$ROOT/vendor/deps/openssl11/usr/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

cd "$ROOT/vendor/apollo-ps4"
make "$@"
ls -lh ./*.pkg
