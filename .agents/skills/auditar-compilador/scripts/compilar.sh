#!/usr/bin/env bash
set -u
cd /tmp/audit/src || exit 1
log=/tmp/audit/logs
mkdir -p "$log" /tmp/audit/bin
{ gcc --version; make --version; nasm -v; uname -a; } > "$log/ambiente.txt" 2>&1
rm -f -- ./*.o ./compiler /tmp/audit/bin/{compiler-normal,compiler-sanitizer}
timeout -k 2 60 make -B > "$log/make-original.txt" 2>&1
rc=$?; echo "$rc" > "$log/make-original.exit"
: > "$log/crlf.txt"
for f in ./*.c ./*.h ./*.cc [Mm]akefile; do
  if [[ -f "$f" ]] && grep -q $'\r' "$f"; then printf '%s\n' "$f" >> "$log/crlf.txt"; fi
done
if ((rc != 0)) && [[ -s "$log/crlf.txt" ]]; then
  for f in ./*.c ./*.h ./*.cc [Mm]akefile; do [[ ! -f "$f" ]] || sed -i 's/\r$//' "$f"; done
  rm -f -- ./*.o ./compiler
  timeout -k 2 60 make -B > "$log/make-normalizado.txt" 2>&1
  rc=$?; echo "$rc" > "$log/make-normalizado.exit"
fi
if ((rc == 0)) && [[ -x compiler ]]; then cp compiler /tmp/audit/bin/compiler-normal; fi
# Compilacao independente para diagnosticos; confira flags reais do Makefile.
mkdir -p /tmp/audit/logs/objects
for f in ./*.c; do
  [[ -f "$f" ]] || continue
  timeout -k 2 60 gcc -Wall -Wextra -O2 -c "$f" -o "/tmp/audit/logs/objects/$(basename "$f" .c).o" > "$log/warnings-$(basename "$f").txt" 2>&1
  echo "$?" > "$log/warnings-$(basename "$f").exit"
done
timeout -k 2 60 gcc -Wall -Wextra -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer ./*.c -lm -o /tmp/audit/bin/compiler-sanitizer > "$log/sanitizer-build.txt" 2>&1
s=$?; echo "$s" > "$log/sanitizer-build.exit"
[[ $s == 0 ]] || rm -f /tmp/audit/bin/compiler-sanitizer
printf 'make final=%s; sanitizer=%s; logs=%s\n' "$rc" "$s" "$log"
[[ -x /tmp/audit/bin/compiler-normal ]]
