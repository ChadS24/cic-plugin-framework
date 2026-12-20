#!/usr/bin/env python3
"""moipq against a fake MOIP server: registry, REG_MODEL, pending 78, NRC,
positive reply, MOST error, and that refused services never reach the wire."""
import pathlib, socket, subprocess, sys, threading

ROOT = pathlib.Path(__file__).resolve().parents[2]
EXE = ROOT / 'out/host' / ('moipq.exe' if sys.platform == 'win32' else 'moipq')


def frame(op, data):
    n = 12 + len(data)
    return bytes([n >> 8, n & 255, 2, 0xdb, 0, 0, 6, 0xf4, 0, 0x50, op, 0]) + data


REGISTRY = bytes([0, 20, 2, 0xdb, 0, 0, 2, 0, 10, 1, 12, 0, 0, 0, 6, 0xf4, 0, 0, 0x31, 1])


def recv_frame(c):
    h = b''
    while len(h) < 4:
        h += c.recv(4 - len(h))
    n = h[0] << 8 | h[1]
    b = h
    while len(b) < n:
        b += c.recv(n - len(b))
    return b


def serve(srv, log, script):
    c, _ = srv.accept()
    c.settimeout(10)
    log.append(recv_frame(c))   # hello
    log.append(recv_frame(c))   # regready
    c.sendall(bytes([0, 8, 6, 0xdb, 0, 1, 0, 2]) + bytes([0, 4, 3, 4]) + REGISTRY)
    log.append(recv_frame(c))   # model
    try:
        while True:
            req = recv_frame(c)
            log.append(req)
            for reply in script.pop(0)(req):
                c.sendall(reply)
    except Exception:
        pass
    c.close()


def run(args, script):
    srv = socket.socket(); srv.bind(('127.0.0.1', 0)); srv.listen(1)
    log = []
    t = threading.Thread(target=serve, args=(srv, log, script), daemon=True); t.start()
    p = subprocess.run([str(EXE), '-p', str(srv.getsockname()[1]), *args],
                       capture_output=True, text=True, timeout=40)
    srv.close()
    return p, log


def main():
    fails = 0
    script = [
        lambda r: [frame(0x0b, b''), frame(0x0c, b'\x12\xf4\x7f\x22\x78'),
                   frame(0x0c, b'\x00\xf4\x62\xf1\x50'),            # other ECU: ignored
                   frame(0x0c, b'\x12\xf4\x62\xf1\x50\x01\x02')],
        lambda r: [frame(0x0c, b'\x12\xf4\x7f\x1a\x12')],
        lambda r: [frame(0x0f, b'\x04\x00')],
    ]
    p, log = run(['12', '22F150', '1A80', '2EF19000', '21F0'], script)
    out = p.stdout
    checks = [
        log[0] == bytes([0, 8, 6, 0xdb, 0, 1, 0, 2]),
        log[2] == bytes([0, 8, 1, 0, 5, 6, 0xf4, 0]),
        log[3] == bytes.fromhex('001102db000006f40050000 0f412 22f150'.replace(' ', '')),
        'req=22F150 result=0' in out and 'data=62F1500102' in out,
        'req=1A80 result=1' in out and 'nrc=12' in out,
        '2EF19000 refused' in out,
        'req=21F0 result=-1' in out and 'most_error=04' in out,
        len(log) == 6,   # the refused 2E never reached the server
    ]
    for i, ok in enumerate(checks):
        if not ok:
            print('FAIL check', i); fails += 1
    if fails:
        print(out, p.stderr, [x.hex() for x in log])
    else:
        print('test_moip_fake OK')
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
