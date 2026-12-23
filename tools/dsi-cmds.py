#!/usr/bin/env python3
"""Decode a Qualcomm downstream panel's qcom,mdss-dsi-*-command property (from a .dts made by dtc) into DSI
packets, or emit them as C for a drm_panel driver (mipi_dsi_*_multi helpers).

    dsi-cmds.py PANEL.dts PROPERTY [--c]

Each downstream command is: dtype last vc ack wait_ms len_hi len_lo payload[len]."""
import re
import sys

DTYPES = {
    0x05: 'dcs_short0', 0x15: 'dcs_short1', 0x39: 'dcs_long',
    0x03: 'gen_short0', 0x13: 'gen_short1', 0x23: 'gen_short2', 0x29: 'gen_long',
    0x37: 'max_return_size', 0x06: 'dcs_read', 0x14: 'gen_read1',
}

DCS_NAMES = {0x11: 'exit_sleep_mode', 0x10: 'enter_sleep_mode', 0x29: 'set_display_on', 0x28: 'set_display_off'}


def prop_bytes(text, prop):
    m = re.search(re.escape(prop) + r'\s*=\s*([\[<])(.*?)[\]>];', text, re.S)
    if not m:
        sys.exit('%s not found' % prop)
    if m.group(1) == '[':
        return bytes(int(b, 16) for b in m.group(2).split())
    out = b''
    for cell in m.group(2).split():                   # dtc printed it as 32-bit cells
        out += int(cell, 0).to_bytes(4, 'big')
    return out


def parse(data):
    cmds, i = [], 0
    while i + 7 <= len(data):
        dtype, last, vc, ack, wait = data[i:i + 5]
        n = (data[i + 5] << 8) | data[i + 6]
        payload = data[i + 7:i + 7 + n]
        if len(payload) != n:
            sys.exit('truncated command at byte %d' % i)
        cmds.append((dtype, wait, payload))
        i += 7 + n
    return cmds


def c_line(dtype, wait, p):
    hexs = ', '.join('0x%02x' % b for b in p)
    kind = DTYPES.get(dtype, '?')
    if kind.startswith('dcs') and len(p) == 1 and p[0] in DCS_NAMES:
        line = 'mipi_dsi_dcs_%s_multi(&dsi_ctx);' % DCS_NAMES[p[0]]
    elif kind.startswith('dcs'):
        line = 'mipi_dsi_dcs_write_seq_multi(&dsi_ctx, %s);' % hexs
    elif kind.startswith('gen'):
        line = 'mipi_dsi_generic_write_seq_multi(&dsi_ctx, %s);' % hexs
    else:
        line = '/* unsupported dtype 0x%02x: %s */' % (dtype, hexs)
    out = ['\t' + line]
    if wait:
        out.append('\tmipi_dsi_msleep(&dsi_ctx, %d);' % wait)
    return out


def main():
    text = open(sys.argv[1]).read()
    cmds = parse(prop_bytes(text, sys.argv[2]))
    if '--c' in sys.argv:
        for c in cmds:
            print('\n'.join(c_line(*c)))
        return
    for dtype, wait, p in cmds:
        print('%-11s wait %3d ms  %s' % (DTYPES.get(dtype, '0x%02x' % dtype), wait, ' '.join('%02x' % b for b in p)))


if __name__ == '__main__':
    main()
