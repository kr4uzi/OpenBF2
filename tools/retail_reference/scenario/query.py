#!/usr/bin/env python3
"""Query client for the server scenario; runs next to the server, on loopback only.

    python3 query.py <rr_out directory> <port> <windows>

For each window N = 1..<windows> it waits for <rr_out>/qN.ready (written by rr_scenario.py while
the server holds still), sends every probe below to 127.0.0.1:<port>, writes the replies to
<rr_out>/qN.json (hex, in arrival order per probe) and creates <rr_out>/qN.done so the scenario
goes on. Arrival times are not recorded. Nothing is sent anywhere but 127.0.0.1.
"""

import json
import os
import socket
import sys
import time

# (name, request bytes). GameSpy query and reporting (QR2) requests start with FE FD, a type byte
# and a four-byte instance key; the older protocol takes backslash-separated words.
KEY = b"RRQ1"
# The server keys of the full reply in key-number order, then the player and team keys.
SERVER_KEYS = [1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 16, 17, 19] + list(range(51, 83))
PLAYER_KEYS = [21, 22, 23, 24, 25, 26, 27, 30]
TEAM_KEYS = [28, 29]


def keys(numbers):
    return bytes([len(numbers)] + numbers)


PROBES = [
    ("qr2-all-split", b"\xfe\xfd\x00" + KEY + b"\xff\xff\xff\x01"),
    ("qr2-all", b"\xfe\xfd\x00" + KEY + b"\xff\xff\xff"),
    ("qr2-all-single", b"\xfe\xfd\x00" + KEY + b"\xff\xff\xff\x00"),
    ("qr2-server-only", b"\xfe\xfd\x00" + KEY + b"\xff\x00\x00"),
    ("qr2-players-only", b"\xfe\xfd\x00" + KEY + b"\x00\xff\x00"),
    ("qr2-teams-only", b"\xfe\xfd\x00" + KEY + b"\x00\x00\xff"),
    ("qr2-keys-1-5-6", b"\xfe\xfd\x00" + KEY + b"\x03\x01\x05\x06\x00\x00"),
    ("qr2-keys-none", b"\xfe\xfd\x00" + KEY + b"\x00\x00\x00"),
    ("qr2-keys-none-flags", b"\xfe\xfd\x00" + KEY + b"\x00\x00\x00\x00"),
    ("qr2-server-keys-all", b"\xfe\xfd\x00" + KEY + keys(SERVER_KEYS) + b"\x00\x00"),
    ("qr2-player-team-keys", b"\xfe\xfd\x00" + KEY + b"\x00" + keys(PLAYER_KEYS) + keys(TEAM_KEYS)),
    ("qr2-unregistered-keys", b"\xfe\xfd\x00" + KEY + keys([9, 12, 200]) + b"\x00\x00"),
    ("qr2-prequery", b"\xfe\xfd\x09" + KEY),
    ("qr2-short", b"\xfe\xfd\x00" + KEY),
    ("qr2-unknown-type", b"\xfe\xfd\x42" + KEY + b"\xff\xff\xff"),
    ("gs1-basic", b"\\basic\\"),
    ("gs1-info", b"\\info\\"),
    ("gs1-rules", b"\\rules\\"),
    ("gs1-players", b"\\players\\"),
    ("gs1-status", b"\\status\\"),
    ("gs1-echo", b"\\echo\\rr reference\\"),
    ("gs1-secure", b"\\secure\\ABCDEF"),
    ("gs1-unknown", b"\\nosuchquery\\"),
    ("garbage-1", b"\x00"),
    ("garbage-ascii", b"hello"),
]

QUIET = 0.4      # a probe is complete once no packet arrived for this long
LIMIT = 3.0      # and never takes longer than this


def probe(port, request):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("127.0.0.1", 0))
    sock.sendto(request, ("127.0.0.1", port))
    replies = []
    start = time.monotonic()
    sock.settimeout(QUIET)
    while time.monotonic() - start < LIMIT:
        try:
            data, addr = sock.recvfrom(65536)
        except socket.timeout:
            break
        replies.append(data.hex())
    sock.close()
    return replies


def main():
    out, port, windows = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    for n in range(1, windows + 1):
        ready = os.path.join(out, "q%d.ready" % n)
        while not os.path.exists(ready):
            if os.path.exists(os.path.join(out, "stop")):
                return
            time.sleep(0.05)
        with open(ready) as f:
            stage = f.read().strip()
        result = {"window": n, "stage": stage, "probes": []}
        for name, request in PROBES:
            result["probes"].append({"name": name, "request": request.hex(),
                                     "replies": probe(port, request)})
        with open(os.path.join(out, "q%d.json" % n), "w") as f:
            json.dump(result, f, sort_keys=True, indent=1)
        open(os.path.join(out, "q%d.done" % n), "w").close()


if __name__ == "__main__":
    main()
