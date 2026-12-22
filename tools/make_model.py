#!/usr/bin/env python3
"""assets/model.obj 생성기. 일부러 "현실의 OBJ"처럼 만든다:
크고 원점에서 벗어난 좌표, 사각형 면, 재질 3개, 법선이 없는 면, 음수 번호."""
import math, os

out, mtl = ["# RenderStudy test model (tools/make_model.py)", "mtllib model.mtl"], []
nv = nt = nn = 0
SCALE, OFFSET = 40.0, (120.0, 15.0, -60.0)


def grid(rows, cols, fn):
    """fn(u, w) -> (위치, 법선). u = 0~1 둘레 방향, w = 0~1. 면은 바깥에서 봤을 때 반시계 방향"""
    global nv, nt, nn
    for j in range(rows + 1):
        for i in range(cols + 1):
            p, n = fn(i / cols, j / rows)
            l = math.sqrt(sum(c * c for c in n)) or 1
            out.append("v %.4f %.4f %.4f" % tuple(p[k] * SCALE + OFFSET[k] for k in range(3)))
            out.append("vt %.4f %.4f" % (i / cols * 4, j / rows * 4))
            out.append("vn %.4f %.4f %.4f" % tuple(c / l for c in n))
    for j in range(rows):
        for i in range(cols):
            a = nv + 1 + j * (cols + 1) + i
            q = (a, a + 1, a + cols + 2, a + cols + 1)
            out.append("f " + " ".join("%d/%d/%d" % (k, k - nv + nt, k - nv + nn) for k in q))
    c = (rows + 1) * (cols + 1)
    nv, nt, nn = nv + c, nt + c, nn + c


PROFILE = [(0.0, 0.26), (0.12, 0.44), (0.35, 0.56), (0.6, 0.42), (0.78, 0.25), (0.9, 0.25), (1.0, 0.33)]


def radius(h):
    """옆모습 점들을 부드럽게 잇는다 (Catmull-Rom)"""
    h = min(max(h, 0.0), 1.0)
    i = max(k for k in range(len(PROFILE) - 1) if PROFILE[k][0] <= h)
    r = [PROFILE[min(max(k, 0), len(PROFILE) - 1)][1] for k in range(i - 1, i + 3)]
    t = (h - PROFILE[i][0]) / (PROFILE[i + 1][0] - PROFILE[i][0])
    return 0.5 * (2 * r[1] + (r[2] - r[0]) * t + (2 * r[0] - 5 * r[1] + 4 * r[2] - r[3]) * t ** 2 + (3 * r[1] - r[0] - 3 * r[2] + r[3]) * t ** 3)


def vase(u, w):
    a, e = u * 2 * math.pi, 1e-3
    slope = (radius(w + e) - radius(w - e)) / (2 * e) / 1.5
    s, c = math.sin(a), math.cos(a)
    return (radius(w) * s, 0.2 + 1.5 * w, radius(w) * c), (s, -slope, c)


def ring(u, w):
    a, b = u * 2 * math.pi, w * 2 * math.pi
    s, c, R, r = math.sin(a), math.cos(a), 0.33, 0.06
    d = R + r * math.cos(b)
    return (d * s, 1.70 + r * math.sin(b), d * c), (math.cos(b) * s, math.sin(b), math.cos(b) * c)


out.append("usemtl ceramic"); grid(24, 32, vase)
out.append("usemtl metal");   grid(12, 32, ring)
# 뚜껑과 받침대: 법선과 UV가 없고 음수 번호를 쓰는 다각형 면
out.append("usemtl base")
for i in range(24):
    a = i * math.pi / 12
    out.append("v %.4f %.4f %.4f" % (0.33 * math.sin(a) * SCALE + OFFSET[0], 1.68 * SCALE + OFFSET[1], 0.33 * math.cos(a) * SCALE + OFFSET[2]))
out.append("f " + " ".join(str(i - 24) for i in range(24)))
for y in (0.0, 0.2):
    for i in range(8):
        a = (i + 0.5) * math.pi / 4
        out.append("v %.4f %.4f %.4f" % ((0.75 * math.sin(a)) * SCALE + OFFSET[0], y * SCALE + OFFSET[1], (0.75 * math.cos(a)) * SCALE + OFFSET[2]))
for i in range(8):
    j = (i + 1) % 8
    out.append("f %d %d %d %d" % (i - 16, j - 16, j - 8, i - 8))
out.append("f " + " ".join(str(i - 8) for i in range(8)))
out.append("f " + " ".join(str(-9 - i) for i in range(8)))

root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets")
os.makedirs(root, exist_ok=True)
open(os.path.join(root, "model.obj"), "w", newline="\n").write("\n".join(out) + "\n")
open(os.path.join(root, "model.mtl"), "w", newline="\n").write(
    "newmtl ceramic\nKd 0.80 0.42 0.34\nnewmtl metal\nKd 0.90 0.78 0.45\nnewmtl base\nKd 0.45 0.52 0.62\n")
