"""Headless Y2 foreground transport shared by the ARM tests."""
import select
import socket
import struct
import subprocess
import zlib

SIZE = 480 * 360 * 4
BACK, SELECT, PLAY = 158, 28, 164


def capture(name, frame, CAPTURES):
    assert len(frame) == SIZE
    if CAPTURES is None:
        return
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag+data))
    ihdr = struct.pack('>IIBBBBB', 480, 360, 8, 6, 0, 0, 0)
    raw = b''.join(b'\0' + frame[i:i+1920] for i in range(0, SIZE, 1920))
    png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b'')
    (CAPTURES / (name + '.png')).write_bytes(png)


class App:
    def __init__(self, path):
        self.socket, peer = socket.socketpair()
        self.socket.settimeout(4)
        with peer:
            self.child = subprocess.Popen([path], stdin=peer, stdout=peer)

    def send(self, code, value=1, wheel=False):
        self.socket.sendall(struct.pack('<IIHHi', 0, 0, 2 if wheel else 1, code, value))

    def frame(self):
        data = bytearray()
        while len(data) < SIZE:
            chunk = self.socket.recv(SIZE-len(data))
            assert chunk, (len(data), self.child.poll())
            data.extend(chunk)
        return bytes(data)

    def still(self):
        return not select.select([self.socket], [], [], 0.18)[0]

    def until_frame(self, expected):
        for _ in range(15):
            if self.frame() == expected:
                return
        raise AssertionError('The previous menu did not return')

    def finish(self, code):
        status = self.child.wait(timeout=4)
        self.socket.close()
        assert status == code, status
