#!/usr/bin/env python3
"""ra-send.py IFACE - every second, from the host's end of a tap, a Router
Advertisement with 3 prefixes (2001:db8:5:N::/64) and one with 20
(2001:db8:4:N::/64), as a router would send them (AT-M29)."""
import socket, struct, sys, time

SRC = bytes.fromhex('fe80000000000000000000fffe000001')
DST = bytes.fromhex('ff020000000000000000000000000001')
MAC = bytes.fromhex('020000000001')


def ra(net, n):
    icmp = struct.pack('!BBHBBHII', 134, 0, 0, 64, 0, 0, 0, 0)      # router lifetime 0
    for i in range(1, n + 1):
        prefix = struct.pack('!HHHH', 0x2001, 0x0db8, net, i) + bytes(8)
        icmp += struct.pack('!BBBBIII', 3, 4, 64, 0xc0, 600, 600, 0) + prefix
    pseudo = SRC + DST + struct.pack('!II', len(icmp), 58) + icmp
    s = sum(struct.unpack(f'!{len(pseudo) // 2}H', pseudo))
    while s >> 16:
        s = (s & 0xffff) + (s >> 16)
    icmp = icmp[:2] + struct.pack('!H', ~s & 0xffff) + icmp[4:]
    ip = struct.pack('!IHBB', 0x60000000, len(icmp), 58, 255) + SRC + DST
    return b'\x33\x33\x00\x00\x00\x01' + MAC + b'\x86\xdd' + ip + icmp


s = socket.socket(socket.AF_PACKET, socket.SOCK_RAW)
s.bind((sys.argv[1], 0))
while True:
    for f in (ra(5, 3), ra(4, 20)):
        try:
            print(s.send(f), flush=True)
        except OSError as e:
            print(e, flush=True)
    time.sleep(1)
