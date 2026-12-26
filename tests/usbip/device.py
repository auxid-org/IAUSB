#!/usr/bin/env python3
"""A USB device that only exists over USB/IP: what is written to endpoint 2 comes back from endpoint 0x81.
Endpoint 0x83 never answers. Endpoint 4 stalls. Vendor 1209, product 0001 (for tests, pid.codes)."""
import socket, struct, threading, sys
TEXTS = {1: "IASoft Test", 2: "Loop [1.0]", 3: "S-42"}
DEVICE = struct.pack("<BBHBBBBHHHBBBB", 18, 1, 0x200, 0xFF, 0, 0, 64, 0x1209, 0x0001, 0x100, 1, 2, 3, 1)
def endpoint(a): return struct.pack("<BBBBHB", 7, 5, a, 2, 512, 0)
EPS = [0x81, 0x02, 0x83, 0x04]
IFACE = struct.pack("<BBBBBBBBB", 9, 4, 0, 0, len(EPS), 0xFF, 0, 0, 0) + b"".join(map(endpoint, EPS))
CONFIG = struct.pack("<BBHBBBBB", 9, 2, 9 + len(IFACE), 1, 1, 0, 0x80, 50) + IFACE
def text(i):
    b = struct.pack("<H", 0x409) if i == 0 else TEXTS.get(i, "").encode("utf-16-le"); return bytes([len(b) + 2, 3]) + b
def everything(c, n):
    d = b""
    while len(d) < n:
        m = c.recv(n - len(d))
        if not m: raise EOFError
        d += m
    return d
INFO = b"/sys/devices/fake/1-1".ljust(256, b"\0") + b"1-1".ljust(32, b"\0") + struct.pack(">IIIHHHBBBBBB", 1, 2, 3, 0x1209, 1, 0x100, 0xFF, 0, 0, 1, 1, 1)
def serve(c):
    version, code, _ = struct.unpack(">HHI", everything(c, 8))
    if code == 0x8005: c.sendall(struct.pack(">HHII", 0x111, 5, 0, 1) + INFO + bytes([0xFF, 0, 0, 0])); return
    everything(c, 32); c.sendall(struct.pack(">HHI", 0x111, 3, 0) + INFO)
    stored = bytearray(); waiting = []
    def answer(seq, status, data=b"", n=None): c.sendall(struct.pack(">IIIIIiIIIIQ", 3, seq, 0, 0, 0, status, len(data) if n is None else n, 0, 0, 0, 0) + data)
    def feed():
        while stored and waiting:
            seq, n = waiting.pop(0); d = bytes(stored[:n]); del stored[:n]; answer(seq, 0, d)
    while True:
        cmd, seq, dev, direction, ep = struct.unpack(">IIIII", everything(c, 20)); rest = everything(c, 28)
        if cmd == 2:
            victim = struct.unpack(">I", rest[:4])[0]; waiting[:] = [w for w in waiting if w[0] != victim]
            c.sendall(struct.pack(">IIIIIi24x", 4, seq, 0, 0, 0, -104)); continue
        n = struct.unpack(">I", rest[4:8])[0]; setup = rest[20:28]; data = everything(c, n) if direction == 0 else b""
        if ep == 0:
            kind, req, value, index, length = struct.unpack("<BBHHH", setup)
            if req == 6 and kind == 0x80:
                t = value >> 8; d = {1: DEVICE, 2: CONFIG}.get(t) or (text(value & 255) if t == 3 else None)
                answer(seq, 0, d[:length]) if d else answer(seq, -32)
            elif kind & 0x80: answer(seq, 0, b"\0\0"[:length])
            else: answer(seq, 0)
        elif direction == 0 and ep == 2: stored += data; answer(seq, 0, n=n); feed()
        elif direction == 1 and ep == 1: waiting.append((seq, n)); feed()
        elif ep == 4: answer(seq, -32)
        # endpoint 3 never answers
s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1); s.bind(("127.0.0.1", 3240)); s.listen()
print("ready", flush=True)
def one(c):
    try: serve(c)
    except (EOFError, OSError): pass
    c.close()
while True:
    c, _ = s.accept(); threading.Thread(target=one, args=(c,), daemon=True).start()
