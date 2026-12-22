#!/usr/bin/env python3
"""DX11과 소프트웨어 렌더러의 캡처를 비교한다.
사용법: compare_ppm.py a.ppm b.ppm [허용 오차(0~255), 기본 3]
출력: 오차를 넘는 픽셀의 비율과 최대 차이"""
import sys


def read(path):
    data = open(path, "rb").read()
    magic, w, h, _, pixels = data.split(maxsplit=3)[:3] + [None, None]
    header = b"P6\n%s %s\n255\n" % (w, h)
    if magic != b"P6" or not data.startswith(header):
        raise ValueError(f"{path}: 지원하지 않는 PPM")
    return int(w), int(h), data[len(header):]


def compare(a, b, tolerance=3):
    wa, ha, pa = read(a)
    wb, hb, pb = read(b)
    if (wa, ha) != (wb, hb):
        raise ValueError("크기가 다름")
    bad = worst = 0
    for i in range(0, len(pa), 3):
        d = max(abs(pa[i] - pb[i]), abs(pa[i + 1] - pb[i + 1]), abs(pa[i + 2] - pb[i + 2]))
        worst = max(worst, d)
        bad += d > tolerance
    return bad / (wa * ha), worst


if __name__ == "__main__":
    ratio, worst = compare(sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 3)
    print(f"다른 픽셀 {ratio * 100:.3f}%  최대 차이 {worst}")
