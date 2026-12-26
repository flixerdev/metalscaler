#!/bin/bash
set -eu
cd "$(dirname "$0")"
swift build -c release
app="${1:-.build/MetalScaler.app}"
mkdir -p "$app/Contents/MacOS"
cp .build/release/MetalScaler "$app/Contents/MacOS/"
cat > "$app/Contents/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>MetalScaler</string>
<key>CFBundleName</key><string>MetalScaler</string>
<key>CFBundleIdentifier</key><string>local.metalscaler.manager</string>
<key>CFBundleVersion</key><string>1</string>
<key>CFBundleShortVersionString</key><string>0.1</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>LSMinimumSystemVersion</key><string>14.0</string>
</dict></plist>
PLIST
codesign --force --sign - "$app"
codesign --verify --strict "$app"
