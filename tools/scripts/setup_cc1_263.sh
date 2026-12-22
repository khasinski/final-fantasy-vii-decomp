#!/usr/bin/env bash
# Build gcc-2.6.3-psx cc1/cpp natively on macOS into tools/old-gcc-2.6.3/.
#
# decompals/old-gcc ships 2.6.3-psx only for Linux; this follows its
# gcc-2.6.3-psx.Dockerfile plus the macOS host bits of gcc-2.7.2-psx-macos.sh.
# The result was checked against ff7-decomp's bin/cc1-psx-26 (run in Docker):
# identical assembly for field_main, battle1, fire, akao and savemenu at -G0
# and -G8. On arm64 the warning printer crashes (old-style varargs), so
# always run this cc1 with -w; warnings never change the generated code.
#
# On Linux, use the prebuilt gcc-2.6.3-psx.tar.gz from old-gcc instead.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$ROOT/tools/old-gcc-2.6.3"
OLDGCC_REV=master

if [ "$(uname -s)" = Linux ]; then
    mkdir -p "$OUT"
    curl -fsSL https://github.com/decompals/old-gcc/releases/download/0.17/gcc-2.6.3-psx.tar.gz | tar xz -C "$OUT"
    echo "installed prebuilt Linux cc1 at $OUT"
    exit 0
fi

export PATH="/usr/bin:/bin:/usr/sbin:/sbin:$PATH"
unset CC CXX
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cd "$WORK"
git clone -q --depth 1 -b "$OLDGCC_REV" https://github.com/decompals/old-gcc.git
P="$WORK/old-gcc/patches"
curl -fsSL https://mirrors.slackware.com/slackware/slackware-2.2.0/source/d/gcc/gcc-2.6.3.tar.gz | tar xz
cd gcc-2.6.3
chmod -R u+w .
patch -s -u -p1 obstack.h -i "$P/obstack-2.7.2.h.patch"
# sdbout-2.6.3.c.patch does not apply on this tree; its intent is to skip
# the host <syms.h>, which macOS does not have.
sed -i '' 's/^#if defined(USG) \&\& !defined(MIPS) \&\& !defined (hpux).*$/#if 0/' sdbout.c
patch -s -u -p1 < "$P/psx-2.5.7.patch"
touch -c cp/parse.y cp/parse.h cp/parse.c
touch insn-config.h

curl -fsL "https://raw.githubusercontent.com/gcc-mirror/gcc/74af13c174714dd3b9f1ded4b39955f003c16361/config.guess" -o config.guess
curl -fsL "https://raw.githubusercontent.com/gcc-mirror/gcc/6fad101f3063d722e3348d07dc93cf737f8709e4/config.sub" -o config.sub
chmod +x config.guess config.sub
python3 - <<'EOF'
s = open('config.sub').read()
open('config.sub', 'w').write(s.replace('| hiux* | abug | nacl*', '| psx* | hiux* | abug | nacl*', 1))
EOF
cp "$P/xm-darwin.h" config/
awk '/^\t\*\)$/ { buf=$0; next }
     buf != "" { if (!done && /echo.*Configuration.*not supported/) {
       print "\t*-apple-darwin*)"; print "\t\txm_file=xm-darwin.h"
       print "\t\tfixincludes=Makefile.in"; print "\t\t;;"; done=1 }
       print buf; buf="" } { print }' configure > configure.tmp
mv configure.tmp configure
chmod +x configure

./configure --target=mips-sony-psx --prefix=/opt/cross --with-endian-little --with-gnu-as >/dev/null
make -j"$(sysctl -n hw.ncpu)" cpp cc1 \
    CFLAGS="-std=gnu89 -w -Wno-int-conversion -Wno-implicit-function-declaration -Wno-return-mismatch -Wno-incompatible-pointer-types" >/dev/null

./cc1 -w -quiet -O2 "$WORK/old-gcc/tests/little_endian.c" -o little_endian.s
grep -qE 'lbu\s\$2,0\(\$4\)' little_endian.s

mkdir -p "$OUT"
cp cc1 cpp "$OUT/"
echo "gcc-2.6.3-psx installed at $OUT"
