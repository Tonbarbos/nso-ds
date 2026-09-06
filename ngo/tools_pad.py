# -*- coding: utf-8 -*-
"""Completa a ROM ate a capacidade declarada no header.

O byte 0x14 do header guarda a capacidade como 128 KB << n. O ndstool escreve
esse campo, mas nao preenche o arquivo ate la - o melonDS entao reclama
"bad ROM size ... (expected ...)" e alguns carregadores recusam a ROM.
"""
import sys, os
p = sys.argv[1]
d = bytearray(open(p, "rb").read())
cap = 128 * 1024 * (1 << d[0x14])
if len(d) < cap:
    d += b"\xFF" * (cap - len(d))
    open(p, "wb").write(d)
    print("    %s: %d -> %d bytes" % (os.path.basename(p), cap - (cap - len(d)), cap))
else:
    print("    ja tem o tamanho da capacidade")
