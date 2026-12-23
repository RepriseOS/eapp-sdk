#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
version=$(awk '/^#define EAPP_SDK_MAJOR / {major=$3} /^#define EAPP_SDK_MINOR / {print major "." $3}' eapp.h)
tag=${1:-v$version.0}
if [[ ! $tag =~ ^v[0-9]+\.[0-9]+\.(0|[1-9][0-9]*)$ || ${tag%.*} != "v$version" ]]; then
  echo "Expected v$version.PATCH, got $tag" >&2
  exit 1
fi
name="repriseos-eapp-sdk-${tag#v}"
mkdir -p build/release
git archive --prefix="$name/" --format=tar.gz -o "build/release/$name.tar.gz" HEAD
(cd build/release && sha256sum "$name.tar.gz" > SHA256SUMS && sha256sum -c SHA256SUMS)
sdk=$(mktemp -d)
trap 'rm -rf "$sdk"' EXIT
tar -xzf "build/release/$name.tar.gz" -C "$sdk" --strip-components=1
cd "$sdk"
test -x eapp-pack
python3 tests/run.py
for example in examples/*/Makefile; do
  make -C "${example%/*}" -j8
done
