"""data2g.tnc: the KISS codec in C++ (native/core/tnc) against the Python
reference. Skips if the module isn't built; `pytest --native` errors
instead."""

import numpy as np

from data2g import tnc


def test_kiss_matches(native, reference):
    T = native.tnc
    rng = np.random.default_rng(0)
    frames = [bytes(rng.integers(0, 256, int(n), dtype=np.uint8)) for n in rng.integers(0, 300, 20)]
    frames += [bytes([0xC0, 0xDB, 0xDC, 0xDD] * 5)]
    wire = b"".join(T.kiss_encode(f, p % 16) for p, f in enumerate(frames))
    assert wire == b"".join(reference(tnc, "kiss_encode")(f, p % 16) for p, f in enumerate(frames))
    d, pd = T.KissDecoder(), reference(tnc, "KissDecoder")()
    for i in range(0, len(wire), 7):
        assert d.feed(wire[i:i + 7]) == pd.feed(wire[i:i + 7])


def test_app_commands_match(native, reference):
    """docs/broadcast.md section 3a's SETHARDWARE text, good and bad, read the same on both sides."""
    T = native.tnc
    cases = [b"APP 0102", b"app fill tag 00ff 0a\r\n", b"FILL TAG ABCD 7e7e", b"APP CLEAR", b"APP", b"APP 123", b"APP zz",
             b"APP TAG 12 00", b"APP 00 00", b"APP " + b"00" * 256, b"FILL " + b"00" * 256, b"FILL " + b"00" * 257,
             b"MODE n10-qpsk-r1/2", b"APPX 00", b"APP\x1c00", b"APPDATA ON", b"appdata off", b"APPDATA",
             b"RXFROM ON", b"rxfrom off\r", b"RXFROM", b"RXFROM ON X"]
    for c in cases:
        assert T.app_command(c) == reference(tnc, "app_command")(c), c
        assert T.appdata_command(c) == reference(tnc, "appdata_command")(c), c
        assert T.rxfrom_command(c) == reference(tnc, "rxfrom_command")(c), c
