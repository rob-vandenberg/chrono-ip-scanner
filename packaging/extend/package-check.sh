#!/usr/bin/env bash
#
# SPDX-License-Identifier: AGPL-3.0-only
#
# Chrono IP Scanner, a program that finds the devices on a network.
# Copyright (C) 2026 Rob Vandenberg
#
# --- Version ------------------------------------------------------------
# package-check.sh 1.5.160
#
# --- Version history ----------------------------------------------------
# v1.5.160: LICENSE in the documentation folder, which the About box shows (changelist DM)
# v1.5.148: The app description in /usr/share/metainfo (changelist DF)
# v1.3.110: The Japanese font in fonts/ and its licence (changelist BV)
# v1.0.2: Only data/services.json: the conversations are in it
# v1.0.1: The program's own files: data/services.json and data/fingerprints.json
# v1.0.0: Initial: the checks of this project's own, moved from build-release.sh: the fonts' licence and the Samba tools
#
# This project's own checks of an installed package. build.sh runs it in every bare test container, as an ordinary
# person, after its standard checks (the licence, the libraries, the start). Exit 0 is a pass.
set -u

[ -f /opt/chrono-ip-scanner/licences/noto-fonts/OFL.txt ] || { echo "THE FONTS LICENCE IS MISSING"; exit 1; }
[ -f /opt/chrono-ip-scanner/licences/noto-fonts/NotoSansCJK-OFL.txt ] || { echo "THE JAPANESE FONT'S LICENCE IS MISSING"; exit 1; }
for file in NotoSansJP-Regular.otf NotoSansJP-Bold.otf; do
    [ -s "/opt/chrono-ip-scanner/fonts/$file" ] || { echo "THE JAPANESE FONT fonts/$file IS MISSING"; exit 1; }
done
for file in services.json; do
    [ -s "/opt/chrono-ip-scanner/data/$file" ] || { echo "THE PROGRAM'S FILE data/$file IS MISSING"; exit 1; }
done
command -v smbclient >/dev/null && command -v net >/dev/null || { echo "THE SAMBA TOOLS ARE MISSING"; exit 1; }
[ -s /usr/share/metainfo/io.github.rob_vandenberg.chrono_ip_scanner.metainfo.xml ] || { echo "THE APP DESCRIPTION IS MISSING"; exit 1; }
[ -s /usr/share/doc/chrono-ip-scanner/LICENSE ] || { echo "THE LICENSE FILE OF THE ABOUT BOX IS MISSING"; exit 1; }
