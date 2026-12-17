#!/usr/bin/env bash
# Package the committed runtime tree. Keep the delivery separate from the
# gallery, full-resolution painting and rendering tools in the repository.
set -euo pipefail
cd "$(dirname "$0")/.."
version=$(cat VERSION)
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
archive="spacedock-light-$version.tar.gz"
files=(colors.toml shell.toml keyboard.rgb preview.png backgrounds extras)
if [[ -n $(git status --porcelain -- VERSION "${files[@]}") ]]; then
  echo 'Commit the runtime files and VERSION before packaging.' >&2
  exit 1
fi
mkdir -p build/releases
git archive --prefix=spacedock-light/ --format=tar.gz -o "build/releases/$archive" HEAD -- "${files[@]}"
(
  cd build/releases
  sha256sum "$archive" >"$archive.sha256"
  sha256sum -c "$archive.sha256"
)
dest=$(mktemp -d)
trap 'rm -rf "$dest"' EXIT
tar -xzf "build/releases/$archive" -C "$dest"
for file in "${files[@]}"; do diff -qr "$file" "$dest/spacedock-light/$file"; done
test -x "$dest/spacedock-light/extras/install"
printf 'Ready in build/releases/%s\n' "$archive"
