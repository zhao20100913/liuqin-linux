#!/usr/bin/env bash
# 把 kit 里的 liuqin 驱动铺进主线树，并补上 Kconfig/Makefile 注册项。
# 用法: scripts/apply-liuqin-drivers.sh <linux 源码目录>
set -euo pipefail
LINUX="${1:?usage: $0 <linux-dir>}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"

cp -a "$ROOT/drivers/." "$LINUX/drivers/"

for f in "$ROOT"/register/*.txt; do
  rel="$(basename "$f" .txt | sed 's/__/\//g')"
  target="$LINUX/$rel"
  [ -f "$target" ] || continue
  key="$(head -1 "$f")"
  if grep -qF -- "$key" "$target"; then
    echo "已注册: $rel"
    continue
  fi
  printf '\n' >> "$target"
  cat "$f" >> "$target"
  echo "追加注册: $rel"
done
echo "liuqin 驱动已铺好"
