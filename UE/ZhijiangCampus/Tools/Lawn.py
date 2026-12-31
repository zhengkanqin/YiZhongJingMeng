"""Bake the campus lawns and small patches of grass. Source geometry in UE metres."""
import io
import json
import math
import numpy as np
from PIL import Image, ImageDraw

EXTRAS = 3


def texture():
    """Seamless six-metre tile. Colour is multiplied by turf vertex colours in UE."""
    rng = np.random.default_rng(914)
    size = 1024

    def field(n):
        # Bicubic interpolation needs two samples across each tile boundary.
        grid = np.pad(rng.standard_normal((n, n)).astype('f'), 2, mode='wrap')
        return np.asarray(Image.fromarray(grid).resize((size, size),
                          Image.Resampling.BICUBIC, box=(2, 2, n+2, n+2)))

    # The high frequencies follow the local lay of the blades. Evaluating the
    # fields modulo the tile size avoids seams in both the colour and normals.
    y, x = np.indices((size, size))
    lean = field(8)*.43 + field(36)*.37 + field(145)*.52
    dx, dy = np.cos(lean), np.sin(lean)
    fibres = rng.normal(0., 1., (size, size)).astype('f')
    grain = np.zeros_like(fibres)
    for i in range(-5, 6):
        u = (x+np.rint(i*dx).astype(int)) % size
        v = (y+np.rint(i*dy).astype(int)) % size
        grain += fibres[v, u]*(1.-abs(i)/7.)
    dry = field(17)*.45 + field(53)*.33 + field(146)*.22
    tone = 4.*field(4) + 4.*field(15) + 7.*field(80) + grain*5.6 + fibres*4.
    rgb = np.stack((134+tone+dry*14, 162+tone+dry*3, 156+tone-dry*11), axis=-1)
    buf = io.BytesIO()
    Image.fromarray(np.clip(rgb, 30, 246).astype('uint8')).save(buf, format='PNG')
    return buf.getvalue()


def patch(kind):
    """One draw per variant. Even the flowers use the same opaque vertex colours."""
    rng = np.random.default_rng(129+kind)
    r = rng.uniform
    up = np.array([0., 0., 1.])
    verts, normals, uv, colours, faces = [], [], [], [], []

    def vertex(p, n, u, v, colour):
        verts.append(p)
        normals.append(n/np.linalg.norm(n))
        uv.append((u, v))
        colours.append(colour)
        return len(verts)-1

    def blade(base, angle, height, reach, width, tint, curved):
        out = np.array([math.cos(angle), math.sin(angle), 0.])
        side = np.array([-out[1], out[0], 0.])
        tip = base + out*reach + up*height
        n = up - out*.42
        a = vertex(base-side*width, n, 0, 1, tint*.39)
        b = vertex(base+side*width, n, 1, 1, tint*.44)
        if curved:
            v = base + up*(height*.69) + out*(reach*.32) + side*r(-.019, .019)
            c = vertex(v-side*width*.74, n, 0, .46, tint*.81)
            d = vertex(v+side*width*.74, n, 1, .46, tint*.95)
            faces.extend(((a, b, c), (c, b, d)))
            a, b = c, d
        t = vertex(tip, up+out*.13, .5, 0, tint*1.24)
        faces.append((a, b, t))

    # Irregularly spaced rosettes leave the ground visible. Dark blade bases
    # stand in for contact shadows since the patches do not cast any shadows.
    for i in range((6, 5, 4)[kind]):
        angle = i*2.39996 + r(-.32, .32)
        spread = r(.16, .36) if i else 0.
        centre = np.array([math.cos(angle)*spread, math.sin(angle)*spread, -.008])
        size = (1., .76, .9)[kind]*r(.76, 1.11)
        green = np.array(((.054, .148, .042), (.084, .162, .039), (.048, .125, .041))[kind])
        for j in range(9 if not i else 7):
            base = centre + np.r_[rng.uniform(-.039, .039, 2), 0.]
            tint = green*r(.78, 1.22)
            if kind == 1 and j == 4:
                tint = np.array([.268, .231, .081])
            blade(base, angle+j*2.39996, size*r(.076, .176), size*r(.027, .114),
                  r(.006, .014), tint, j % 3 == 0)
        if kind == 2:
            # A few yellow oxalis flowers on the taller tufts, five petals each.
            h = r(.135, .204)
            blade(centre, angle, h+.003, 0., .0038, green, False)
            head = centre+up*h
            for j in range(5):
                a = angle + math.tau*j/5
                axis = np.array([math.cos(a), math.sin(a), 0.])
                side = np.array([-axis[1], axis[0], 0.])*.008
                end = head+axis*.019+up*r(.004, .01)
                v = vertex(head, up, .5, 1, (.58, .173, .008))
                vertex(end+side, up, 1, 0, (.88, .66, .098))
                vertex(end-side, up, 0, 0, (.8, .54, .066))
                faces.append((v, v+1, v+2))
    return tuple(np.asarray(a) for a in (verts, normals, uv, colours, faces))


class Layout:
    """Collect a top-down mask from the geometry actually exported for the level."""
    # Coordinates of the campus walls. Pixels are east, north. Vertices are
    # north, east, height, and GLB translations are east, height, -north.
    origin = np.array([-348., -64.])
    extent = np.array([530., 392.])
    density = 7

    def __init__(self, paths):
        dims = tuple(self.extent.astype(int)*self.density)
        self.ground = Image.new('L', dims)
        self.beds = Image.new('L', dims)
        self.squares = Image.new('L', dims)
        self.blockers = Image.new('L', dims)
        self.paths = json.loads(paths.read_text(encoding='utf8'))
        self.heights = {}

    def pixels(self, ne):
        return np.rint((ne[..., ::-1]-self.origin)*self.density).astype('i')

    def observe(self, name, sections, places):
        if name.startswith('Lawn'):
            return
        block = ImageDraw.Draw(self.blockers)
        if name.startswith('Grove') or name in ('Pine', 'Streetlight', 'Lantern'):
            for p in places:
                e, _, s = p['translation']
                xy = self.pixels(np.array([-s, e]))
                radius = math.ceil(self.density*(.49 if name.startswith('Grove') else .48)
                                   *max(p.get('scale', (1., 1., 1.))))
                block.ellipse(tuple(xy-radius)+tuple(xy+radius), fill=1)
            return
        garden = name.endswith('_Garden')
        # The footprint of each structural shell also covers interiors, entrances
        # and the paved bays under connecting walkways.
        shell = name.endswith(('_West', '_East', '_FrontWest', '_FrontEast', '_Bridge', '_Walk'))
        shell |= name in ('Culture', 'CultureWest', 'CultureEast', 'Gatehouse', 'Gate', 'Flag',
                          'Arts', 'Auditorium', 'Gym', 'Residence', 'Dining', 'Kitchen',
                          'Apartment', 'Track', 'Pitch', 'Stand', 'Basketball', 'Courts',
                          'CoreMasonry', 'PorchGarden', 'GardenStone')
        if not (shell or garden or name in ('Ground', 'Plaza', 'Lake', 'Stone', 'Terrace')):
            return
        for place in places:
            e, h, s = place.get('translation', (0., 0., 0.))
            scale = np.asarray(place.get('scale', (1., 1., 1.)))[[2, 0, 1]]
            q = place.get('rotation', (0., 0., 0., 1.))
            a = -2*math.atan2(q[1], q[3])
            c, d = math.cos(a), math.sin(a)
            matrix = scale[:, None]*np.array([[c, d, 0.], [-d, c, 0.], [0., 0., 1.]])
            if shell:
                v = np.concatenate([x[0] for batches in sections.values() for x in batches])
                xy = self.pixels((v@matrix)[:, :2]+[-s, e])
                block.rectangle(tuple(xy.min(0))+tuple(xy.max(0)), fill=1)
                continue
            for surface, batches in sections.items():
                for v, _, _, _, indices in batches:
                    world = v@matrix+[-s, e, h]
                    faces = np.asarray(indices).reshape(-1, 3)
                    z = world[faces, 2]
                    if surface == 'grass' and (name == 'Ground' or garden):
                        # Ignore the side faces, bottoms and elevated floral
                        # crescents in front of the gate.
                        if not garden:
                            for tri in self.pixels(world[:, :2])[faces[z.min(1)>0]].reshape(-1, 6).tolist():
                                block.polygon(tri, fill=1)
                            if not np.any(world[:, 2]<0):
                                continue
                        top = world[:, 2].max() if garden else world[world[:, 2]<0, 2].max()
                        self.heights[garden] = top
                        draw = ImageDraw.Draw(self.beds if garden else self.ground)
                        faces = faces[np.all(abs(z-top)<.001, axis=1)]
                    else:
                        draw = block
                        # Under courtyard planters and paving is the same large
                        # site-wide lawn slab as under the roads. Exclude it
                        # separately so taller strands never poke through tiles.
                        if garden and surface == 'pave':
                            paving = ImageDraw.Draw(self.squares)
                            for tri in self.pixels(world[:, :2])[faces].reshape(-1, 6).tolist():
                                paving.polygon(tri, fill=1)
                        floor = .35 if garden else -.05
                        faces = faces[(z.min(1)<floor+1.4) & (z.max(1)>floor+.002)]
                    for tri in self.pixels(world[:, :2])[faces].reshape(-1, 6).tolist():
                        draw.polygon(tri, fill=1)

    def append(self, chunk):
        # The additional world-space walkways are imported separately from
        # campus.bin but use the same source of truth as the campus chart.
        draw = ImageDraw.Draw(self.blockers)
        for sector in self.paths.values():
            for _, e, n, E, N, width, _ in sector:
                p, q = np.array([n, e]), np.array([N, E])
                delta = q-p
                edge = np.array([delta[1], -delta[0]])*(width*.5/np.linalg.norm(delta))
                polygon = np.array([p+edge, q+edge, q-edge, p-edge])
                draw.polygon(self.pixels(polygon).ravel().tolist(), fill=1)

        rng = np.random.default_rng(60217)
        patches = [patch(i) for i in range(EXTRAS)]
        maximum = max(np.linalg.norm(v[:, :2], axis=1).max() for v, *_ in patches)
        margin = math.ceil(maximum*1.21*self.density)+1
        slots = [[] for _ in patches]
        for raised, image in enumerate((self.ground, self.beds)):
            clear = (np.asarray(image)>0) & (np.asarray(self.blockers)==0)
            if not raised:
                clear &= np.asarray(self.squares)==0
            # Erode the planting region by the full footprint of a rotated
            # patch, including one extra pixel for rasterisation uncertainty.
            for axis in range(2):
                current = clear.copy()
                for k in range(1, margin+1):
                    clear &= np.roll(current, k, axis) & np.roll(current, -k, axis)
            clear[:margin] = clear[-margin:] = False
            clear[:, :margin] = clear[:, -margin:] = False
            step = .88 if raised else 1.13
            e, n = np.meshgrid(*[np.arange(a+step*.5, a+b-step*.5, step)
                                 for a, b in zip(self.origin, self.extent)])
            e += rng.uniform(-.42, .42, e.shape)*step
            n += rng.uniform(-.42, .42, n.shape)*step
            x, y = self.pixels(np.stack((n, e), axis=-1)).transpose(2, 0, 1)
            drift = np.sin(e*.51+n*.36)+np.cos(e*.78-n*.29)+np.sin(n*.97)
            keep = (rng.random(e.shape) < .51+.19*drift) & clear[y, x]
            for east, north in zip(e[keep], n[keep]):
                angle = rng.uniform(0., math.pi)
                horizontal = rng.uniform(.71, 1.21)
                height = rng.uniform(.63, 1.17)
                variant = rng.random()
                wild = .16 if raised else .041
                k = 2 if variant < wild else int(variant > .63)
                slots[k].append(dict(translation=[east, self.heights[raised], -north],
                                     rotation=[0., math.sin(angle), 0., math.cos(angle)],
                                     scale=[horizontal, height, horizontal]))
        for i, mesh in enumerate(patches):
            chunk('Lawn'+str(i), ('草坪 · 细叶', '草坪 · 短丛', '草坪 · 酢浆草')[i],
                  {'GrassTips': [mesh]}, slots[i], 0, 9)
