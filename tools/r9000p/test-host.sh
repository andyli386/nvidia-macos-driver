#!/bin/bash
# Build and run only host-side fixtures and static checks.
set -eu
cd "$(dirname "$0")/../.."
out=$(mktemp -d "${TMPDIR:-/tmp}/r9000p-test.XXXXXXXX")
trap 'rm -rf "$out"' EXIT
u=tools/r9000p
clang++ -std=c++17 tools/test_r9000p_dp.cpp -o "$out/dp"
"$out/dp"
clang -arch x86_64 "$u/audio/DisplayMixer.s" "$u/audio/route-check.c" -o "$out/route"
"$out/route"
clang -arch x86_64 -c "$u/audio/DisplayMixer.s" -o "$out/DisplayMixer.o"
/usr/bin/python3 -IB "$u/audio/verify-mixer.py" "$out/DisplayMixer.o"
clang++ -std=c++17 -O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all "$u/ce81/mock-v8.cpp" -o "$out/ce"
"$out/ce"
cmp kexts/NVRM/nvrm_ce_trial.h kexts/NVRMFB/nvrm_ce_trial.h
/usr/bin/python3 -IB "$u/ce81/check-registrations.py" --source
(cd "$u/ce81"; /usr/bin/python3 -IB test-next.py)
clang -O2 -Wall -Wextra -Wno-unused-parameter -fobjc-arc -framework Foundation -framework Metal -framework IOSurface "$u/ce81/measure-sizes81.m" -o "$out/measure-sizes81"
echo "Host checks passed. No drivers installed or settings changed."
