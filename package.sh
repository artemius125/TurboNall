#!/bin/bash
set -eo pipefail
export LANG=en_US.UTF-8
bash build.sh
version=$(/usr/libexec/PlistBuddy -c 'Print CFBundleShortVersionString' Info.plist)
dest="$PWD/TurboNal-$version.dmg"
stage=$(mktemp -d /tmp/turbonal-stage.XXXXXX)
ditto TurboNal.app "$stage/TurboNal.app"
ln -s /Applications "$stage/Applications"
hdiutil create -quiet -fs HFS+ -format UDZO -volname "TurboNal $version" -srcfolder "$stage" "$dest"
hdiutil verify "$dest"
echo "$dest"
