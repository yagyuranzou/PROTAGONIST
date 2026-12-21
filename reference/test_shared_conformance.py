"""Cross-language RCS-01 conformance check for the shared v1 TSV vectors."""
import math
from pathlib import Path

def forward(s, p):
    x, y, z, w = s
    k, l, alpha, beta = p
    y1 = y + k * math.sin(x + alpha * z)
    x1 = x + y1
    w1 = w + l * math.sin(z + beta * x1)
    z1 = z + w1
    return (x1, y1, z1, w1)

def inverse(s, p):
    x1, y1, z1, w1 = s
    k, l, alpha, beta = p
    z0 = z1 - w1
    w0 = w1 - l * math.sin(z0 + beta * x1)
    x0 = x1 - y1
    y0 = y1 - k * math.sin(x0 + alpha * z0)
    return (x0, y0, z0, w0)

def main():
    path = Path(__file__).resolve().parent.parent / "visual-lab" / "rcs01_conformance_v1.tsv"
    count = 0
    for line in path.read_text(encoding="utf-8").splitlines():
        if not line or line.startswith("#"):
            continue
        v = [float(x) for x in line.split()]
        state, params, expected_f, expected_i = v[:4], v[4:8], v[8:12], v[12:16]
        actual_f = forward(state, params)
        actual_i = inverse(actual_f, params)
        assert max(abs(a-b) for a,b in zip(actual_f, expected_f)) <= 2e-14
        assert max(abs(a-b) for a,b in zip(actual_i, expected_i)) <= 2e-14
        count += 1
    print(f"PASS: {count} shared RCS-01 conformance vectors")
if __name__ == "__main__":
    main()
