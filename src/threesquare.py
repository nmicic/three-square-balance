#!/usr/bin/env python3
"""threesquare.py -- pure-Python reference for the three-square minimal spread.

s3(n) = min over n = x^2 + y^2 + z^2 (x >= y >= z >= 0) of (x - z): the spread of
the most balanced three-square representation. Slow but transparent; used to
cross-check the C engine (src/threesquare.c) and the PARI scanner. For scale use
the C engine.

    python3 threesquare.py 445          # s3(445) and the minimal triple
    python3 threesquare.py --records N  # record locations of s3 over k = 1..N
"""
import sys
from math import isqrt


def is_sum_of_three(n: int) -> bool:
    """Legendre: n is a sum of three squares iff n != 4^a (8b + 7)."""
    if n < 1:
        return n == 0                       # 0 = 0^2 + 0^2 + 0^2; avoid the n//4 loop
    while n % 4 == 0:
        n //= 4
    return n % 8 != 7


def s3_tuple(n: int):
    """Return (x, y, z, spread) of a minimal-spread representation, or None."""
    if n < 0:
        return None
    if n == 0:
        return (0, 0, 0, 0)
    best = None
    zr = isqrt(n // 3)                      # largest z with 3 z^2 <= n
    for z in range(zr, -1, -1):
        m = n - z * z                       # = x^2 + y^2, with x >= y >= z
        xlo = isqrt(m // 2)
        while 2 * xlo * xlo < m:            # ceil(sqrt(m/2)) so that y <= x
            xlo += 1
        if best is not None and xlo - z >= best[3]:
            break                           # x - z only grows as z falls
        xhi = isqrt(m)                       # x <= sqrt(m) so that y >= 0
        for x in range(xlo, xhi + 1):
            if best is not None and x - z >= best[3]:
                break
            y2 = m - x * x
            y = isqrt(y2)
            if y * y == y2 and y >= z:
                best = (x, y, z, x - z)
                break
    return best


def s3(n: int):
    t = s3_tuple(n)
    return None if t is None else t[3]


def records(N: int):
    rec = -1
    for k in range(1, N + 1):
        s = s3(k)
        if s is not None and s > rec:
            rec = s
            yield k, s


def main(argv):
    if len(argv) == 3 and argv[1] == "--records":
        for k, s in records(int(argv[2])):
            print(k, s)
        return
    if len(argv) == 2:
        n = int(argv[1])
        t = s3_tuple(n)
        if t is None:
            print(f"n={n} is not a sum of three squares (4^a(8b+7))")
        else:
            x, y, z, s = t
            print(f"n={n}  s3={s}  tightest=({x},{y},{z})  sum={x*x+y*y+z*z}")
        return
    print(__doc__)


if __name__ == "__main__":
    main(sys.argv)
