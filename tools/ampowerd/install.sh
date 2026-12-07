#!/bin/bash
# ampowerd: cap the CPU on battery / closed lid, restore boost on AC.
# Run with sudo.
set -e
cd "$(dirname "$0")"
clang -arch x86_64 -framework IOKit -framework CoreFoundation ampowerd.c -o /tmp/ampowerd
cp /tmp/ampowerd /usr/local/bin/ampowerd
chown root:wheel /usr/local/bin/ampowerd
chmod 755 /usr/local/bin/ampowerd
mkdir -p /usr/local/etc
[ -f /usr/local/etc/ampower.conf ] || echo "AC_CPB=1" > /usr/local/etc/ampower.conf
cp local.ampowerd.plist /Library/LaunchDaemons/local.ampowerd.plist
chown root:wheel /Library/LaunchDaemons/local.ampowerd.plist
chmod 644 /Library/LaunchDaemons/local.ampowerd.plist
launchctl bootout system/local.ampowerd 2>/dev/null || true
launchctl bootstrap system /Library/LaunchDaemons/local.ampowerd.plist
echo "installed; policy file: /usr/local/etc/ampower.conf (AC_CPB=1 boost / 0 steady 2GHz)"
