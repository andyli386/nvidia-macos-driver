#!/bin/bash
# Isolated rebuild. Run with paths to the prepared 620.70.06 tree and Darwin archive.
set -euo pipefail
: "${OGKM:?set OGKM to an absolute path to the prepared 620.70.06 tree}"
: "${KMS_ARCHIVE:?set KMS_ARCHIVE to an absolute Darwin NVKMS archive path}"
[[ "$OGKM" == /* && "$KMS_ARCHIVE" == /* && -f "$KMS_ARCHIVE" && -f "$OGKM/.nm-patches" ]]
export OGKM KMS_ARCHIVE
cd "$(dirname "$0")/../.."
out=$(mktemp -d "${TMPDIR:-/tmp}/ce81-build.XXXXXXXX")
echo "Build directory $out"
bash build/fb_build.sh kexts "$out/fb"
bash build/build_nvrm.sh kexts/NVRM "$OGKM" "$out/rm"
bundle="$out/rm/NVRM.kext"
# The original packaging stage sets both versions before ad-hoc signing.
# Keep plist byte order and whitespace for comparison with the reference build.
/usr/bin/python3 -IB - "$bundle/Contents/Info.plist" <<'PY'
import pathlib, plistlib, sys
p = pathlib.Path(sys.argv[1])
raw = p.read_bytes()
info = plistlib.loads(raw)
for key in ['CFBundleShortVersionString','CFBundleVersion']:
    if info[key] != '0.1':
        sys.exit('Unexpected input version')
    info[key] = '3.4.1'
new = raw.replace(b'<string>0.1</string>', b'<string>3.4.1</string>')
if plistlib.loads(new) != info:
    sys.exit('Unexpected plist delta')
p.write_bytes(new)
PY
/usr/bin/codesign --sign - --timestamp=none "$bundle"
/usr/bin/codesign --verify --strict "$bundle"
fb="$out/fb/NVRMFB.kext/Contents/MacOS/NVRMFB"
rm="$bundle/Contents/MacOS/NVRM"
/usr/bin/python3 -IB tools/r9000p/ce81/check-registrations.py --binary "$fb"
/usr/bin/shasum -a 256 "$fb" "$rm"
(cd "$out" && /usr/bin/shasum -a 256 -c - <<'HASH'
20dc2dbd2bff7f413dbe3479df754ceb6ec071443fac72a14b1d89e35d1eef2a  fb/NVRMFB.kext/Contents/MacOS/NVRMFB
b50b54191e2ba01234ab889a0e8e0e16dfd7cfc7581ee2e5befe21866c18c4e5  rm/NVRM.kext/Contents/MacOS/NVRM
HASH
)
