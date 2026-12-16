"""Stress the displacement envelope for the qualified Legacy domain shader."""

from math import dist, hypot
from pathlib import Path
from random import Random


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def unit(v):
    length = hypot(*v)
    return tuple(x / length for x in v)


def weighted(weights, points):
    return tuple(dot(weights, axis) for axis in zip(*points))


def displaced(points, normals, masks, weights, surface, bump, detail):
    # The domain shader averages the point and its weighted projections
    # onto the three tangent planes before applying the two texture taps.
    p = weighted(weights, points)
    tangent = []
    for vertex, normal in zip(points, normals):
        delta = dot(normal, vertex) - dot(normal, p)
        tangent.append(tuple(x + delta * n for x, n in zip(p, normal)))
    smooth = tuple((x + y) / 2 for x, y in zip(p, weighted(weights, tangent)))
    height = (2 * bump - 1) + 7 * (detail - 0.5)
    scale = 0.9 * surface * (1 - dot(weights, masks)) * max(0, 1 - hypot(*smooth) / 28)
    normal = unit(weighted(weights, normals))
    return tuple(x + height * scale * n for x, n in zip(smooth, normal))


def radius(points, masks, surface):
    edge = max(dist(points[i], points[i - 1]) for i in range(3))
    distance = hypot(*points[0])
    smooth = edge * 0.335 + distance * 0.001 + 0.001
    fade = min(1, max(0, (edge + smooth - distance) * 0.0357 + 1.001))
    return smooth + fade * abs(surface) * (4.1 * max(abs(1 - m) for m in masks) + 0.001)


root = Path(__file__).resolve().parents[1] / "ThirdParty/3Dmigoto"
guard = (root / "D3D_Shaders/MetroPatchCulling.inl").read_text()
for constant in ("0.335000", "0.001000", "0.035700", "1.001000", "4.100000"):
    assert f"l({constant})" in guard
assert 'emit("if_nz r5.w")' in guard
assert '"cb0[6]", "-cb0[6]", "cb0[7]", "-cb0[7]"' in guard

rng = Random(417)
sample = rng.uniform
rejected = 0
for trial in range(8000):
    center = tuple(sample(-40, 40) for _ in range(3))
    size = 10 ** sample(-4, 2)
    points = [tuple(x + size * sample(-1, 1) for x in center) for _ in range(3)]
    normals = [unit([sample(-1, 1) for _ in range(3)]) for _ in range(3)]
    masks = [sample(-1, 2) for _ in range(3)]
    surface = sample(-2, 2)
    bound = radius(points, masks, surface)
    # Different left/right and up/down slopes, including strongly asymmetric views.
    planes = [(1, 0, sample(0.2, 3)), (-1, 0, sample(0.2, 3)),
              (0, 1, sample(0.2, 3)), (0, -1, sample(0.2, 3))]
    outside = [n for n in planes if max(dot(n, p) for p in points) + hypot(*n) * bound < -0.001]
    rejected += bool(outside)
    a, b = sorted([rng.random(), rng.random()])
    for weights in [(a, b - a, 1 - b), (1 / 3,) * 3, (a, 1 - a, 0), (1, 0, 0)]:
        for tap in (0, 1):
            result = displaced(points, normals, masks, weights, surface, tap, tap)
            assert dist(result, weighted(weights, points)) <= bound
            assert all(dot(n, result) < 0 for n in outside)
assert 0 < rejected < 8000
print("PASS: 64,000 displaced points within patch bounds, including edges and corners.")
