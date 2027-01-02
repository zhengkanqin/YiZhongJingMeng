"""Check the generated masonry in memory with python -B Tools/CheckStructure.py.

Coordinates are east, north, height in metres. This checks axis-aligned solids
from the generators, before export. Run the UE walking tests separately for
the cooked collision, original GLB furnishings and moving door leaves.
"""
from functools import lru_cache

import numpy as np

import CampusRevision as campus
import MainBuilding


@lru_cache(None)
def boxes(label):
    """Read the eight corners of each kit.box after module placement."""
    result = []
    for vertices, faces in campus.K.G[label].values():
        points = np.asarray(vertices)
        for face in faces:
            if len(face) != 4:
                continue
            i = face[0]
            if face != (i, i + 3, i + 2, i + 1):
                continue
            block = points[i:i + 8]
            lo, hi = block.min(axis=0), block.max(axis=0)
            if len(block) == 8 and (np.isclose(block, lo) | np.isclose(block, hi)).all():
                result.append((*lo, *hi))
    return np.array(result).T


class Structure:
    def __init__(self, *labels):
        self.name = ' + '.join(labels)
        self.bounds = np.concatenate([boxes(key) for key in labels], axis=1)
        self.count = 0

    def solid(self, x, y, z):
        lo_x, lo_y, lo_z, hi_x, hi_y, hi_z = self.bounds
        hit = ((lo_x <= x) & (x <= hi_x) & (lo_y <= y) & (y <= hi_y)
               & (lo_z <= z) & (z <= hi_z))
        if not hit.any():
            raise AssertionError(f'{self.name} missing infill at {(x, y, z)}')
        self.count += 1

    def walk(self, x, y, z):
        # Keep 28 cm clear on both sides of a route. Check adjacent steps
        # independently, allowing the next riser to project above this one.
        a, b, c, d, e, f = self.bounds
        floor = ((a <= x + 1e-6) & (d >= x - 1e-6) & (b <= y + 1e-6)
                 & (e >= y - 1e-6) & (abs(f - z) < .11))
        blocked = ((a < x + .28) & (d > x - .28) & (b < y + .28)
                   & (e > y - .28) & (c < z + 2.) & (f > z + .22))
        if not floor.any() or blocked.any():
            fault = 'obstruction' if blocked.any() else 'floor gap'
            raise AssertionError(f'{self.name} {fault} at {(x, y, z)}')
        self.count += 1

    def route(self, *points):
        for a, b in zip(points, points[1:]):
            steps = int(np.ceil(np.linalg.norm(np.subtract(b, a)) / .10))
            for point in np.linspace(a, b, steps + 1):
                self.walk(*point)


def stairs(part, x, y, depth, levels):
    for level in range(levels - 1):
        z = .12 + campus.FLOOR * level
        half = campus.FLOOR / 2
        for step in range(12):
            t = (step + .5) / 12
            rise = half * (step + 1) / 12
            part.walk(x + 2 - 5.23*t, y + 1.58, z + rise)
            part.walk(x - 3.23 + 5.23*t, y + depth - 1.58, z + half + rise)
        for offset in (1.58, depth / 2, depth - 1.58):
            part.walk(x - 4.96, y + offset, z + half)


def galleries():
    count = 0
    for zone, _, west, east, front, pitch, bays in campus.WINGS:
        keys = [zone + suffix for suffix in ('_West', '_East', '_Bridge')]
        # The two shorter rear bridges come from the input GLB.
        if zone == 'Cui':
            keys.append('Cui_Walk')
        else:
            keys.extend([zone + '_FrontWest', zone + '_FrontEast'])
        part = Structure(*keys)
        for x in (west, east):
            stairs(part, x, front, pitch, 4)
            if zone != 'Cui':
                short = zone == 'Hui' and x == east
                stairs(part, x, 49.8 if short else 38., 5.44 if short else 5.89, 2)
                for z in (.12, .12 + campus.FLOOR):
                    part.route((x + 5, front - .6, z), (x + 5, front + .6, z))
        for level in (1, 2):
            z = .12 + level * campus.FLOOR
            mid = front + pitch / 2
            part.route((west + 5, mid, z), (east - 8.1, mid, z),
                       (east - 8.1, front + .67, z), (east + 4.78, front + .67, z))
            rear = front + (8.5 if bays == 12 else 9.5) * pitch
            part.route((west + 5, rear, z), (west + 6.79, rear, z))
            part.route((east - 6.79, rear, z), (east + 5, rear, z))
            for side in (-1, 1):
                for delta in np.linspace(1.84, pitch / 2, 24):
                    part.solid(west + 6.62, rear + side * delta, z + .6)
        count += part.count
    return count


def doorways(rooms):
    sections = {}
    for room in rooms:
        zone, x, y = room['zone'], room['x'], room['y']
        main = zone == 'Culture'
        if main:
            label = 'CultureEast' if x > 0 else 'CultureWest'
        else:
            _, _, west, east, front, _, _ = next(b for b in campus.WINGS if b[0] == zone)
            label = zone + ('_Front' if y < front else '_') + ('West' if x < (west + east)/2 else 'East')
        if label not in sections:
            sections[label] = Structure(label)
        part = sections[label]
        scale = campus.MAIN_WID if main else 1
        for v in (1.36, room['length'] - 1.36):
            part.route(*(campus.world(room, u * scale, v, 0) for u in (3.69, 5.96)))
            for side in (-1, 1):
                part.solid(*campus.world(room, 5.03 * scale, v + side * .59, 1.4))
                part.solid(*campus.world(room, 5.03 * scale, v + side * .69, 1.4))
    return sum(p.count for p in sections.values())


def tower():
    part = Structure('CoreRooms', 'MainStairs', 'CoreMasonry', 'CultureEast', 'CultureWest')
    for side in (-1, 1):
        for f in range(1, 6):
            z = campus.DECK + 4.1 * f
            x = side * 5.428
            part.route((x, 185.22, z), (x, 188.48, z))
            if f < 4:
                part.route((side * 18.6, 185.185, z), (side * 21.35, 185.185, z))
                for y in (188.1, 193.95, 199.8):
                    for h in np.linspace(z - .18, z + .03, 9):
                        part.solid(side * 59.56, y, h)
    return part.count


def main():
    rooms = []
    campus.wings(rooms, [])
    campus.additions(rooms)
    campus.centre_wings(rooms)
    campus.link_passage()
    MainBuilding.upper_rooms([], [])
    for name, count in (('Galleries and stairs', galleries()),
                        ('Classroom doors and jambs', doorways(rooms)),
                        ('Tower and wing junctions', tower())):
        print(f'{name} passed {count} checks')


if __name__ == '__main__':
    main()
