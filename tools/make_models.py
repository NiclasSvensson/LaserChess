#!/usr/bin/env python3
"""Generates the 3D models for the board in assets/models. Needs only Python.

    python3 tools/make_models.py

The turret (assets/models/laser_turret.glb) is a separate model. The materials below
start with the same five as the turret, in the same order, since the game looks
them up by number.

Units: one tile is 2 wide, the top of the board is y = 0, and lasers travel at
y = BEAM. Mirrors have their exit towards +x, like in the 2D art.
"""
import json
import math
import os
import struct

BEAM = 0.75
FLOOR = -0.55       # Where the turrets stand

STEEL, GLOW, DARK, ARMOR, ACCENT, MIRROR, RAIL, ARROW = range(8)
MATERIALS = [
    # name, color, metallic, roughness, emission
    ("Metal_Steel", (0.36, 0.38, 0.41), 1.0, 0.30, None),
    ("Energy_Glow", (0.02, 0.65, 1.00), 0.0, 0.30, (0.02, 0.65, 1.00)),
    ("Metal_Dark", (0.045, 0.05, 0.06), 0.8, 0.42, None),
    ("Armor_Light", (0.62, 0.65, 0.68), 0.25, 0.42, None),
    ("Accent", (0.85, 0.22, 0.02), 0.1, 0.45, None),
    ("Mirror", (0.55, 0.60, 0.95), 1.0, 0.08, None),
    ("Rail_Glow", (0.10, 0.75, 1.00), 0.0, 0.30, (0.10, 0.75, 1.00)),
    ("Arrow_Glow", (1.00, 0.20, 0.65), 0.0, 0.30, (1.00, 0.20, 0.65)),
]


def sub(a, b): return tuple(x - y for x, y in zip(a, b))
def dot(a, b): return sum(x*y for x, y in zip(a, b))
def cross(a, b): return (a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0])


def unit(a):
    length = math.sqrt(dot(a, a))
    return tuple(x/length for x in a) if length > 1e-9 else (0.0, 1.0, 0.0)


def moved(x=0, y=0, z=0, yaw=0):
    """A function that turns a point (or a direction) around y and moves it."""
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))

    def apply(p, direction=False):
        q = (c*p[0] + s*p[2], p[1], -s*p[0] + c*p[2])
        return q if direction else (q[0] + x, q[1] + y, q[2] + z)
    return apply


class Model:
    def __init__(self):
        self.triangles = {}     # material -> list of (points, normals)

    def triangle(self, material, points, normals=None):
        flat = unit(cross(sub(points[1], points[0]), sub(points[2], points[0])))
        self.triangles.setdefault(material, []).append((points, normals or [flat]*3))

    def polygon(self, material, points, outward):
        """A flat convex polygon that faces the outward direction."""
        normal = cross(sub(points[1], points[0]), sub(points[2], points[0]))
        if dot(normal, outward) < 0:
            points = points[::-1]
        for i in range(1, len(points) - 1):
            self.triangle(material, [points[0], points[i], points[i + 1]])

    def box(self, material, size, place, bevel=0.02):
        """A box with beveled edges, centered around the origin before placing."""
        h = [s/2 for s in size]
        b = min(bevel, min(h)*0.9)

        def corner(signs, axis):
            return tuple(signs[i]*(h[i] if i == axis else h[i] - b) for i in range(3))

        def add(points):
            middle = tuple(sum(p[i] for p in points) for i in range(3))
            self.polygon(material, [place(p) for p in points], place(middle, True))

        signs = (-1, 1)
        for axis in range(3):
            u, v = (axis + 1) % 3, (axis + 2) % 3
            for s in signs:
                face = []
                for a, c in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                    k = [0, 0, 0]
                    k[axis], k[u], k[v] = s, a, c
                    face.append(corner(k, axis))
                add(face)
            for a in signs:         # The bevels along this axis
                for c in signs:
                    k1, k2 = [0, 0, 0], [0, 0, 0]
                    k1[axis], k1[u], k1[v] = -1, a, c
                    k2[axis], k2[u], k2[v] = 1, a, c
                    add([corner(k1, u), corner(k2, u), corner(k2, v), corner(k1, v)])
        for a in signs:
            for c in signs:
                for d in signs:
                    add([corner((a, c, d), i) for i in range(3)])

    def prism(self, material, outline, bottom, top, place, bevel=0.0):
        """An outline of convex (x, z) points pulled up from bottom to top."""
        cx = sum(p[0] for p in outline)/len(outline)
        cz = sum(p[1] for p in outline)/len(outline)

        def inset(p):
            length = math.hypot(p[0] - cx, p[1] - cz)
            k = (length - bevel)/length
            return (cx + (p[0] - cx)*k, cz + (p[1] - cz)*k)

        low = [(x, bottom, z) for x, z in outline]
        mid = [(x, top - bevel, z) for x, z in outline]
        high = [(q[0], top, q[1]) for q in map(inset, outline)]
        self.polygon(material, [place(p) for p in high], (0, 1, 0))
        self.polygon(material, [place(p) for p in low], (0, -1, 0))
        for i in range(len(outline)):
            j = (i + 1) % len(outline)
            out = ((outline[i][0] + outline[j][0])/2 - cx, 0.01, (outline[i][1] + outline[j][1])/2 - cz)
            self.polygon(material, [place(p) for p in (low[i], low[j], mid[j], mid[i])], place(out, True))
            if bevel:
                self.polygon(material, [place(p) for p in (mid[i], mid[j], high[j], high[i])], place(out, True))

    def lathe(self, material, profile, place, segments=40, axis="y"):
        """A closed (radius, height) outline, counterclockwise, spun around an axis."""
        def point(r, h, angle):
            a, b = r*math.cos(angle), r*math.sin(angle)
            return place((a, h, -b) if axis == "y" else (h, a, b))

        def normal(nr, nh, angle):
            a, b = nr*math.cos(angle), nr*math.sin(angle)
            return place((a, nh, -b) if axis == "y" else (nh, a, b), True)

        for (r1, h1), (r2, h2) in zip(profile, profile[1:] + profile[:1]):
            if r1 < 1e-6 and r2 < 1e-6:
                continue
            nr, nh = h2 - h1, r1 - r2
            length = math.hypot(nr, nh)
            nr, nh = nr/length, nh/length
            for i in range(segments):
                a, b = 2*math.pi*i/segments, 2*math.pi*(i + 1)/segments
                quad = [(r1, h1, a), (r1, h1, b), (r2, h2, b), (r2, h2, a)]
                for tri in ((0, 1, 2), (0, 2, 3)):
                    points = [point(*quad[k]) for k in tri]
                    normals = [normal(nr, nh, quad[k][2]) for k in tri]
                    face = cross(sub(points[1], points[0]), sub(points[2], points[0]))
                    if dot(face, face) < 1e-14:
                        continue
                    if dot(face, normals[0]) < 0:
                        points.reverse()
                        normals.reverse()
                    self.triangle(material, points, normals)

    def save(self, name):
        data = b""
        views, accessors, primitives = [], [], []
        for material in sorted(self.triangles):
            attributes = {}
            triangles = self.triangles[material]
            for key, part in (("POSITION", 0), ("NORMAL", 1)):
                values = [v for t in triangles for v in t[part]]
                views.append({"buffer": 0, "byteOffset": len(data), "byteLength": 12*len(values), "target": 34962})
                accessor = {"bufferView": len(views) - 1, "componentType": 5126, "count": len(values), "type": "VEC3"}
                if key == "POSITION":
                    accessor["min"] = [min(v[i] for v in values) for i in range(3)]
                    accessor["max"] = [max(v[i] for v in values) for i in range(3)]
                accessors.append(accessor)
                attributes[key] = len(accessors) - 1
                data += b"".join(struct.pack("<3f", *v) for v in values)
            primitives.append({"attributes": attributes, "material": material})

        materials = []
        for mat_name, color, metallic, roughness, emission in MATERIALS:
            material = {"name": mat_name, "pbrMetallicRoughness": {
                "baseColorFactor": [*color, 1], "metallicFactor": metallic, "roughnessFactor": roughness}}
            if emission:
                material["emissiveFactor"] = list(emission)
            materials.append(material)

        gltf = {
            "asset": {"version": "2.0", "generator": "LaserChess make_models.py"},
            "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"name": name, "mesh": 0}],
            "meshes": [{"name": name, "primitives": primitives}], "materials": materials,
            "accessors": accessors, "bufferViews": views, "buffers": [{"byteLength": len(data)}],
        }
        text = json.dumps(gltf, separators=(",", ":")).encode()
        text += b" "*(-len(text) % 4)
        path = os.path.join(os.path.dirname(__file__), "..", "assets", "models", name + ".glb")
        with open(path, "wb") as f:
            f.write(struct.pack("<4sII", b"glTF", 2, 12 + 8 + len(text) + 8 + len(data)))
            f.write(struct.pack("<I4s", len(text), b"JSON") + text)
            f.write(struct.pack("<I4s", len(data), b"BIN\0") + data)
        count = sum(len(t) for t in self.triangles.values())
        print(f"{name}.glb: {count} triangles")


def ring(inner, outer, bottom, top, bevel=0.015):
    return [(inner, bottom), (outer, bottom), (outer, top - bevel), (outer - bevel, top),
            (inner + bevel, top), (inner, top - bevel)]


HERE = moved()


def make_tile():
    """The fixed part of a mirror tile, which the mirror turns inside."""
    m = Model()
    m.box(DARK, (1.94, 0.62, 1.94), moved(y=-0.31), 0.05)
    m.lathe(ARMOR, ring(0.87, 0.955, -0.02, 0.045), HERE, 48)
    m.lathe(GLOW, ring(0.895, 0.925, 0.0, 0.055, 0.004), HERE, 48)
    for x in (-0.82, 0.82):
        for z in (-0.82, 0.82):
            m.lathe(STEEL, [(0, 0), (0.06, 0), (0.06, 0.025), (0.045, 0.04), (0, 0.04)], moved(x, 0, z), 6)
    m.save("tile")


def make_mirror():
    """Turntable with the ">" mirror, the tunnel through it and the exit arrows."""
    m = Model()
    m.lathe(STEEL, [(0, -0.12), (0.85, -0.12), (0.85, 0.035), (0.825, 0.06), (0, 0.06)], HERE, 48)
    m.lathe(DARK, ring(0.0001, 0.76, 0.0, 0.072, 0.01), HERE, 48)

    # The way of the laser is marked on the floor, with arrows at the exit
    for side in (-1, 1):
        m.box(RAIL, (0.60, 0.02, 0.022), moved(0.40, 0.075, 0.17*side), 0.004)
        m.box(RAIL, (0.022, 0.02, 0.56), moved(0.10, 0.075, 0.45*side), 0.004)
    for x in (0.26, 0.47):
        for side in (-1, 1):
            outline = [(x + 0.17, 0.0), (x + 0.07, 0.0), (x - 0.03, 0.115*side), (x + 0.07, 0.115*side)]
            m.prism(ARROW, outline, 0.06, 0.1, HERE)

    # Two mirrors that meet in the middle, with their front faces through it
    for side in (-1, 1):
        length, thick = 0.80, 0.075
        # Along the mirror, which leans 45 degrees away from the exit
        ax, az = -math.sqrt(0.5), side*math.sqrt(0.5)
        yaw = math.degrees(math.atan2(-az, ax))
        # Pushed back so that the front face is the one through the middle
        bx, bz = -math.sqrt(0.5)*thick/2, -side*math.sqrt(0.5)*thick/2

        def at(along, y, back=0.0, bx=bx, bz=bz, ax=ax, az=az, yaw=yaw):
            k = 1 + back/(thick/2)
            return moved(ax*along + bx*k, y, az*along + bz*k, yaw)

        m.box(ARMOR, (length, 0.16, thick + 0.05), at(length/2, 0.14), 0.025)
        m.box(MIRROR, (length - 0.04, 0.80, thick - 0.01), at(length/2, 0.62), 0.006)
        m.box(ARMOR, (length, 0.07, thick + 0.05), at(length/2, 1.05), 0.02)
        m.box(RAIL, (length - 0.06, 0.03, 0.045), at(length/2, 1.09), 0.006)
        m.box(ARMOR, (0.09, 1.06, thick + 0.07), at(length - 0.02, 0.59), 0.025)
        m.box(ARROW, (0.075, 0.05, thick + 0.03), at(length - 0.02, 1.135), 0.012)

    # The tunnel behind the mirrors
    pipe = lambda inner, outer, start, end: [(inner, start), (outer, start), (outer, end), (inner, end)]
    at_beam = moved(y=BEAM)
    m.lathe(DARK, pipe(0.085, 0.125, -0.74, -0.24), at_beam, 24, "x")
    m.lathe(ARMOR, pipe(0.085, 0.165, -0.80, -0.70), at_beam, 24, "x")
    m.lathe(RAIL, pipe(0.09, 0.135, -0.815, -0.80), at_beam, 24, "x")
    for x in (-0.60, -0.48, -0.36):
        m.lathe(RAIL, pipe(0.10, 0.132, x - 0.02, x + 0.02), at_beam, 24, "x")
    m.box(DARK, (0.12, BEAM - 0.1, 0.07), moved(-0.64, BEAM/2, 0), 0.015)
    m.save("mirror")


def make_pad():
    """The platform a turret stands on. The board is towards +z."""
    m = Model()
    m.box(DARK, (1.94, 0.35, 2.6), moved(y=FLOOR - 0.175, z=-0.1), 0.06)
    m.box(DARK, (1.7, 0.04, 2.0), moved(y=FLOOR), 0.015)
    for x in (-0.91, 0.91):
        m.box(GLOW, (0.035, 0.03, 2.2), moved(x, FLOOR + 0.005, 0), 0.006)
    m.save("pad")


def make_back_mirror():
    """Stands behind a turret and faces +z, towards the board."""
    m = Model()
    m.box(MIRROR, (1.40, 0.44, 0.05), moved(y=BEAM), 0.006)
    m.box(DARK, (1.44, 0.48, 0.06), moved(y=BEAM, z=-0.05), 0.015)
    for y in (BEAM - 0.25, BEAM + 0.25):
        m.box(ARMOR, (1.60, 0.07, 0.15), moved(y=y, z=-0.02), 0.02)
    m.box(RAIL, (1.40, 0.025, 0.04), moved(y=BEAM + 0.29, z=-0.02), 0.005)
    for x in (-0.76, 0.76):
        m.box(ARMOR, (0.12, 0.62, 0.17), moved(x, BEAM, -0.02), 0.025)
        m.box(ARROW, (0.09, 0.04, 0.11), moved(x, BEAM + 0.325, -0.02), 0.01)
        m.box(DARK, (0.10, BEAM - FLOOR - 0.2, 0.10), moved(x*0.8, (BEAM - 0.2 + FLOOR)/2, -0.05), 0.02)
        m.box(STEEL, (0.24, 0.06, 0.26), moved(x*0.8, FLOOR + 0.02, -0.05), 0.02)
    m.save("back_mirror")


def make_portal():
    """A ring around the origin, facing x."""
    m = Model()
    m.lathe(ARMOR, [(0.60, -0.07), (0.70, -0.07), (0.74, -0.03), (0.74, 0.03), (0.70, 0.07), (0.60, 0.07)],
            HERE, 40, "x")
    m.lathe(GLOW, [(0.575, -0.03), (0.61, -0.03), (0.61, 0.03), (0.575, 0.03)], HERE, 40, "x")
    for i in range(8):
        angle = 2*math.pi*(i + 0.5)/8
        a, b = math.cos(angle), math.sin(angle)

        def place(p, direction=False, a=a, b=b):
            q = (p[0], p[1]*a - p[2]*b, p[1]*b + p[2]*a)
            return q if direction else (q[0], q[1] + 0.71*a, q[2] + 0.71*b)
        m.box(DARK, (0.20, 0.13, 0.20), place, 0.025)
        m.box(GLOW, (0.215, 0.05, 0.05), place, 0.01)
    m.save("portal")


make_tile()
make_mirror()
make_pad()
make_back_mirror()
make_portal()
