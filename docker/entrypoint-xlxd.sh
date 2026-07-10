#!/bin/sh
# xlxd container entrypoint: ensure runtime dirs exist, then run the daemon
# in the foreground (Phase 1 -f flag) so it is PID 1-friendly for Docker.
set -e

# state / list files live here (whitelist, blacklist, interlink, dmrid.dat...)
mkdir -p /xlxd
# xml status file default location (/var/log/xlxd.xml) — dashboard reads it
mkdir -p /var/log

CONFIG="${XLXD_CONFIG:-/etc/xlxd/xlxd.ini}"

if [ ! -f "$CONFIG" ]; then
    echo "No config at $CONFIG — mount one there (see /etc/xlxd/xlxd.ini.sample)." >&2
    echo "Example: docker run -v \$PWD/xlxd.ini:/etc/xlxd/xlxd.ini ..." >&2
    exit 1
fi

exec /usr/local/bin/xlxd -f -c "$CONFIG"
