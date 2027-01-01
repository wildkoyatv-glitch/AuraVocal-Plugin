#!/bin/bash
# ==============================================================================
#  Axeia Vocal - macOS installer
#
#  Build the plugin first (see README_BUILD.md), then from any folder:
#      ./Installer/Build_Mac_Installer.sh
#
#  Output: Installer/Output/AxeiaVocal_macOS_Installer.pkg
#
#  Optional environment variables, needed for a public release:
#      APP_SIGN_ID        "Developer ID Application: Your Name (TEAMID)"
#      INSTALLER_SIGN_ID  "Developer ID Installer: Your Name (TEAMID)"
#      NOTARY_PROFILE     profile saved with: xcrun notarytool store-credentials
# ==============================================================================

set -euo pipefail

readonly PRODUCT="AxeiaVocal"        # file name
readonly DISPLAY_NAME="Axeia Vocal"
readonly COMPANY="Aklatan Ni Pepe V3"
readonly PACKAGE_ID="com.aklatannipepev3.axeiavocal"
readonly MINIMUM_MACOS="10.13" # keep in step with Plugin/CMakeLists.txt

INSTALLER_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
readonly INSTALLER_DIR
readonly ARTEFACTS="$INSTALLER_DIR/../Plugin/build/${PRODUCT}_artefacts/Release"
readonly VST3="$ARTEFACTS/VST3/$PRODUCT.vst3"
readonly AU="$ARTEFACTS/AU/$PRODUCT.component"
readonly OUTPUT_DIR="$INSTALLER_DIR/Output"
readonly OUTPUT="$OUTPUT_DIR/${PRODUCT}_macOS_Installer.pkg"

APP_SIGN_ID="${APP_SIGN_ID:-}"
INSTALLER_SIGN_ID="${INSTALLER_SIGN_ID:-}"
NOTARY_PROFILE="${NOTARY_PROFILE:-}"

fail() { echo "Error: $*" >&2; exit 1; }

# ------------------------------------------------------------------------------
#  Checks
# ------------------------------------------------------------------------------
[[ "$(uname -s)" == "Darwin" ]] || fail "this script must run on macOS."

if [[ -n "$NOTARY_PROFILE" && ( -z "$APP_SIGN_ID" || -z "$INSTALLER_SIGN_ID" ) ]]; then
    fail "notarization also needs APP_SIGN_ID and INSTALLER_SIGN_ID."
fi

for bundle in "$VST3" "$AU"; do
    binary="$bundle/Contents/MacOS/$PRODUCT"
    [[ -f "$binary" ]] || fail "$bundle was not found. Build the plugin in Release mode first."

    architectures="$(lipo -archs "$binary")"

    for wanted in x86_64 arm64; do
        [[ " $architectures " == *" $wanted "* ]] \
            || fail "$(basename "$bundle") is not a Universal Binary (found: $architectures)."
    done
done

VERSION="$(/usr/libexec/PlistBuddy -c "Print :CFBundleShortVersionString" "$VST3/Contents/Info.plist")"
readonly VERSION

WORK_DIR="$(mktemp -d)"
readonly WORK_DIR
trap 'rm -rf "$WORK_DIR"' EXIT

mkdir -p "$WORK_DIR/packages" "$WORK_DIR/resources" "$OUTPUT_DIR"

# ------------------------------------------------------------------------------
#  One component package per plugin format
# ------------------------------------------------------------------------------
build_component() # bundle, short name, install folder
{
    local bundle="$1" short_name="$2" install_folder="$3"
    local root="$WORK_DIR/$short_name"
    local staged components index=0
    staged="$root/$(basename "$bundle")"
    components="$WORK_DIR/$short_name.plist"

    echo "Packaging $(basename "$bundle")"
    mkdir -p "$root"
    ditto "$bundle" "$staged"

    if [[ -n "$APP_SIGN_ID" ]]; then
        codesign --force --options runtime --timestamp --sign "$APP_SIGN_ID" "$staged"
    elif ! codesign --verify --strict "$staged" 2>/dev/null; then
        # Apple Silicon refuses to load code that has no signature at all.
        codesign --force --sign - "$staged"
    fi

    codesign --verify --strict "$staged"

    # By default the macOS installer updates a copy it finds elsewhere on the disk,
    # such as your build folder, instead of installing to the plugin folder.
    pkgbuild --analyze --root "$root" "$components"

    while /usr/libexec/PlistBuddy -c "Print :$index" "$components" >/dev/null 2>&1; do
        /usr/libexec/PlistBuddy -c "Delete :$index:BundleIsRelocatable" "$components" >/dev/null 2>&1 || true
        /usr/libexec/PlistBuddy -c "Add :$index:BundleIsRelocatable bool false" "$components"
        index=$((index + 1))
    done

    pkgbuild --root "$root" \
             --component-plist "$components" \
             --identifier "$PACKAGE_ID.$short_name" \
             --version "$VERSION" \
             --install-location "$install_folder" \
             "$WORK_DIR/packages/$short_name.pkg"
}

build_component "$VST3" "vst3" "/Library/Audio/Plug-Ins/VST3"
build_component "$AU"   "au"   "/Library/Audio/Plug-Ins/Components"

# ------------------------------------------------------------------------------
#  Combined installer
# ------------------------------------------------------------------------------
cat > "$WORK_DIR/resources/welcome.html" <<HTML
<!DOCTYPE html>
<html>
<head><meta charset="utf-8"></head>
<body style="font-family: -apple-system, sans-serif; font-size: 13px;">
<h2>$DISPLAY_NAME $VERSION</h2>
<p>by $COMPANY</p>
<p>This installs the $DISPLAY_NAME vocal channel strip for all users of this Mac:</p>
<ul>
<li>VST3, for most DAWs</li>
<li>Audio Unit, for Logic Pro and GarageBand</li>
</ul>
<p>Please quit your DAW before continuing.</p>
</body>
</html>
HTML

cat > "$WORK_DIR/distribution.xml" <<XML
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="2">
    <title>$DISPLAY_NAME $VERSION by $COMPANY</title>
    <welcome file="welcome.html" mime-type="text/html"/>
    <options customize="allow" require-scripts="false" hostArchitectures="x86_64,arm64"/>
    <domains enable_anywhere="false" enable_currentUserHome="false" enable_localSystem="true"/>
    <volume-check>
        <allowed-os-versions><os-version min="$MINIMUM_MACOS"/></allowed-os-versions>
    </volume-check>
    <choices-outline>
        <line choice="vst3"/>
        <line choice="au"/>
    </choices-outline>
    <choice id="vst3" title="VST3 plugin" description="Installs to /Library/Audio/Plug-Ins/VST3">
        <pkg-ref id="$PACKAGE_ID.vst3"/>
    </choice>
    <choice id="au" title="Audio Unit plugin" description="Installs to /Library/Audio/Plug-Ins/Components">
        <pkg-ref id="$PACKAGE_ID.au"/>
    </choice>
    <pkg-ref id="$PACKAGE_ID.vst3" version="$VERSION">vst3.pkg</pkg-ref>
    <pkg-ref id="$PACKAGE_ID.au" version="$VERSION">au.pkg</pkg-ref>
</installer-gui-script>
XML

product_arguments=(--distribution "$WORK_DIR/distribution.xml"
                   --package-path "$WORK_DIR/packages"
                   --resources "$WORK_DIR/resources")

if [[ -n "$INSTALLER_SIGN_ID" ]]; then
    product_arguments+=(--sign "$INSTALLER_SIGN_ID" --timestamp)
fi

productbuild "${product_arguments[@]}" "$OUTPUT"

if [[ -n "$NOTARY_PROFILE" ]]; then
    echo "Sending to Apple for notarization. This can take several minutes."
    xcrun notarytool submit "$OUTPUT" --keychain-profile "$NOTARY_PROFILE" --wait
    xcrun stapler staple "$OUTPUT"
fi

echo
echo "Created: $OUTPUT"

if [[ -z "$NOTARY_PROFILE" ]]; then
    echo "This installer is not notarized, so other Macs will show a security warning."
fi
