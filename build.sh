#!/bin/sh
# Baut xinput1_3.dll (KOFAccess) und KOFAccessSpeech.exe - ohne Windows-SDK
set -e
cd "$(dirname "$0")"
mkdir -p build out
B=build
# Importbibliotheken aus den Deklarationen in win.h
gen() { # $1 dll  $2 Abschnittsmarke
  echo "LIBRARY $1" > $B/$1.def; echo "EXPORTS" >> $B/$1.def
  awk -v sec="$2" '/^\/\/ /{cur=$2} cur==sec && /DECLIMP/ { if (match($0,/WINAPI [A-Za-z_0-9]+\(/)) { n=substr($0,RSTART+7,RLENGTH-8); print n } }' src/win.h >> $B/$1.def
  llvm-dlltool -m i386:x86-64 -d $B/$1.def -l $B/$1.lib
}
gen kernel32.dll kernel32
gen user32.dll user32
gen ole32.dll ole32
gen shell32.dll shell32
CF="--target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-builtin -fno-stack-protector -fno-math-errno -fms-extensions -Wall -Wno-unused-function -Wno-missing-braces -mno-red-zone"
for f in rt log speech input hooks ue ui battle menu main; do
  clang $CF -c src/$f.c -o $B/$f.o
done
lld-link /dll /nodefaultlib /entry:DllMain /machine:x64 /def:src/xinput1_3.def /out:out/xinput1_3.dll /map:build/xinput1_3.map \
  $B/rt.o $B/log.o $B/speech.o $B/input.o $B/hooks.o $B/ue.o $B/ui.o $B/battle.o $B/menu.o $B/main.o \
  $B/kernel32.dll.lib $B/user32.dll.lib $B/ole32.dll.lib $B/shell32.dll.lib /opt:ref
# Sprachserver (32 Bit)
(cd speech && GOOS=windows GOARCH=386 go build -trimpath -ldflags "-H windowsgui -s -w" -o ../out/KOFAccessSpeech.exe .)
ls -la out
