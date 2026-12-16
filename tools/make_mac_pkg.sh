#!/bin/bash
# Builds the macOS installer: Ohmwood-EnigmaLabs-macOS.pkg
# Usage: tools/make_mac_pkg.sh <dir with VST3/ AU/ Standalone/> <output.pkg>
# The input is the "Ohmwood-macOS" CI artifact (universal binaries).
set -euo pipefail
export COPYFILE_DISABLE=1

SRC="$1"
OUT="$2"
ID=com.enigmalabs.ohmwood
VERSION=1.0.0
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

stage() { # <bundle> <install dir> <component id>
    local root="$WORK/root-$3"
    mkdir -p "$root"
    cp -R "$1" "$root/"
    chmod -R u+rwX,go+rX "$root"
    xattr -cr "$root"
    codesign --force --deep -s - "$root/$(basename "$1")" 2>/dev/null
    xattr -cr "$root"
    pkgbuild --root "$root" --install-location "$2" \
        --identifier "$ID.$3" --version "$VERSION" \
        "$WORK/$3.pkg" >/dev/null
}

stage "$SRC/VST3/Ohmwood-EnigmaLabs.vst3"       /Library/Audio/Plug-Ins/VST3       vst3
stage "$SRC/AU/Ohmwood-EnigmaLabs.component"    /Library/Audio/Plug-Ins/Components au
stage "$SRC/Standalone/Ohmwood-EnigmaLabs.app"  /Applications                      app

cat > "$WORK/distribution.xml" <<EOF
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>Ohmwood by Enigma Labs</title>
    <organization>com.enigmalabs</organization>
    <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
    <os-version min="11.0"/>
    <choices-outline>
        <line choice="vst3"/>
        <line choice="au"/>
        <line choice="app"/>
    </choices-outline>
    <choice id="vst3" title="VST3 plugin" description="Installs to /Library/Audio/Plug-Ins/VST3"><pkg-ref id="$ID.vst3"/></choice>
    <choice id="au" title="Audio Unit (Logic, GarageBand)" description="Installs to /Library/Audio/Plug-Ins/Components"><pkg-ref id="$ID.au"/></choice>
    <choice id="app" title="Standalone app" description="Installs to /Applications"><pkg-ref id="$ID.app"/></choice>
    <pkg-ref id="$ID.vst3">vst3.pkg</pkg-ref>
    <pkg-ref id="$ID.au">au.pkg</pkg-ref>
    <pkg-ref id="$ID.app">app.pkg</pkg-ref>
</installer-gui-script>
EOF

productbuild --distribution "$WORK/distribution.xml" --package-path "$WORK" "$OUT" >/dev/null
echo "Built $OUT"
