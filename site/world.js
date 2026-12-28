// Генератори світу Goodrock, перенесені з C++ один до одного:
//   hills   src/world/gen/HillsGenerator.cpp, OreGenerator.cpp, Trees.cpp
//   islands mods/islands/Islands.cpp
// Math.fround потрібен там, де в C++ float: інакше висоти інколи відрізнялися б на блок.
(function (root) {
    'use strict';
    const f = Math.fround;
    const SIZE = 16;
    const MASK = (1n << 64n) - 1n;

    // src/world/gen/Random.hpp
    class Random {
        constructor(seed) { this.state = seed & MASK; }
        next() {
            this.state = (this.state + 0x9e3779b97f4a7c15n) & MASK;
            let z = this.state;
            z = ((z ^ (z >> 30n)) * 0xbf58476d1ce4e5b9n) & MASK;
            z = ((z ^ (z >> 27n)) * 0x94d049bb133111ebn) & MASK;
            return z ^ (z >> 31n);
        }
        unit() { return Number(this.next() >> 40n) / 16777216; }
        between(from, to) { return f(from + f(this.unit() * (to - from))); }
    }
    const u32 = value => BigInt(value >>> 0);
    const chunkSeed = (cx, cz, seed) =>
        ((u32(cx) * 0x9e3779b185ebca87n) & MASK) ^ ((u32(cz) * 0xc2b2ae3d27d4eb4fn) & MASK) ^ u32(seed);

    const clamp01 = t => Math.min(Math.max(t, 0), 1);
    const smooth = t => f(f(t * t) * f(3 - f(2 * t)));
    const lerp = (a, b, t) => f(a + f(t * f(b - a)));

    function randomAt(seed, x, z) {
        let h = seed | 0;
        h ^= Math.imul(x, 374761393);
        h = Math.imul(h ^ (h >>> 15), 2246822519);
        h ^= Math.imul(z, 668265263);
        h = Math.imul(h ^ (h >>> 13), 3266489917);
        h ^= h >>> 16;
        return (h & 0xffffff) / 16777216;
    }

    function noise(seed, x, z, shift) {
        const size = 1 << shift;
        const nx = x >> shift, nz = z >> shift;
        const tx = smooth(f((x & (size - 1)) / size));
        const tz = smooth(f((z & (size - 1)) / size));
        const north = lerp(randomAt(seed, nx, nz), randomAt(seed, nx + 1, nz), tx);
        const south = lerp(randomAt(seed, nx, nz + 1), randomAt(seed, nx + 1, nz + 1), tx);
        return lerp(north, south, tz);
    }

    const SPAWN = 8, WATER = 13;
    const REGION = 160, LENGTH = 160, BANK = 12, POND = 5;
    const ORES = [
        {block: 'coal', veins: 24, size: 17, minY: 1, maxY: 64},
        {block: 'iron', veins: 16, size: 9, minY: 1, maxY: 48},
    ];

    class Hills {
        constructor(seed) {
            this.seed = seed >>> 0;
            this.floor = 0;
            this.rivers = new Map();
            this.chunks = new Map();
            this.veins = new Map();
        }

        land(x, z) {
            const hills = noise(this.seed, x, z, 6);
            const ridge = noise(this.seed + 5, x, z, 8);
            const mountain = smooth(clamp01(f(f(ridge - f(0.65)) / 0.25)));
            return f(f(8 + f(f(hills * hills) * 48)) + f(mountain * 70));
        }

        natural(x, z) {
            const height = f(f(this.land(x, z) + f(noise(this.seed, x, z, 4) * 8)) + f(noise(this.seed, x, z, 3) * 2));
            const distance = f(Math.sqrt((x - SPAWN) ** 2 + (z - SPAWN) ** 2));
            return Math.trunc(lerp(15, height, smooth(clamp01(f(f(distance - 24) / 40)))));
        }

        river(rx, rz) {
            const key = rx + ',' + rz;
            if (!this.rivers.has(key)) this.rivers.set(key, this.trace(rx, rz));
            return this.rivers.get(key);
        }

        trace(rx, rz) {
            const random = new Random(chunkSeed(rx, rz, this.seed + 7));
            let x = 0, z = 0, lowest = 30, found = false;
            for (let i = 0; i < 6; ++i) {
                const tryX = f(f(rx + random.unit()) * REGION);
                const tryZ = f(f(rz + random.unit()) * REGION);
                const land = this.land(Math.floor(tryX), Math.floor(tryZ));
                if (land > lowest) { x = tryX; z = tryZ; lowest = land; found = true; }
            }
            if (!found) return [];

            let dirX = random.between(-1, 1), dirZ = random.between(-1, 1);
            let water = Infinity;
            const river = [];
            for (let i = 0; i < LENGTH; ++i) {
                const bx = Math.floor(x), bz = Math.floor(z);
                if (Math.abs(bx - SPAWN) < 80 && Math.abs(bz - SPAWN) < 80) return [];
                const land = this.land(bx, bz);
                if (land > lowest + 3) break;
                lowest = Math.min(lowest, land);
                const ground = this.natural(bx, bz);
                water = Math.min(water, WATER + Math.max(Math.trunc((ground - 1 - WATER) / 2), 0) * 2);
                river.push({x, z, radius: f(1.5 + f(f(i / LENGTH) * 1.5)), water});
                if (ground < WATER - 1) break;
                const slopeX = f(this.land(bx + 4, bz) - land);
                const slopeZ = f(this.land(bx, bz + 4) - land);
                const bend = f(noise(this.seed + 6, bx, bz, 4) - 0.5);
                const nextX = f(f(f(dirX * 2) - slopeX) - f(dirZ * bend));
                const nextZ = f(f(f(dirZ * 2) - slopeZ) + f(dirX * bend));
                const length = f(Math.sqrt(f(f(nextX * nextX) + f(nextZ * nextZ))));
                if (length < 0.01) break;
                dirX = f(nextX / length);
                dirZ = f(nextZ / length);
                x = f(x + dirX);
                z = f(z + dirZ);
            }
            if (river.length < 24) return [];
            const last = river[river.length - 1];
            if (last.water > WATER) last.radius = POND;
            return river;
        }

        riversNear(cx, cz) {
            const near = SIZE + 2 + POND + BANK;
            const fromX = cx * SIZE - near, toX = cx * SIZE + SIZE + near;
            const fromZ = cz * SIZE - near, toZ = cz * SIZE + SIZE + near;
            const region = block => Math.floor(block / REGION);
            const points = [];
            for (let rx = region(fromX - LENGTH); rx <= region(toX + LENGTH); ++rx) {
                for (let rz = region(fromZ - LENGTH); rz <= region(toZ + LENGTH); ++rz) {
                    for (const p of this.river(rx, rz)) {
                        if (p.x >= fromX && p.x <= toX && p.z >= fromZ && p.z <= toZ) points.push(p);
                    }
                }
            }
            return points;
        }

        rough(x, z, rivers) {
            const column = {ground: this.natural(x, z), water: 0, fall: 0};
            let nearest = null, distance = BANK;
            for (const p of rivers) {
                const dx = f(x + 0.5 - p.x), dz = f(z + 0.5 - p.z);
                const toWater = f(f(Math.sqrt(f(f(dx * dx) + f(dz * dz)))) - p.radius);
                if (toWater < distance) { distance = toWater; nearest = p; }
            }
            if (nearest) {
                const water = nearest.water, aboveLakes = water > WATER;
                if (distance <= 0) {
                    column.water = water;
                    column.ground = aboveLakes ? water - 1 : Math.min(column.ground, water - 1);
                    return column;
                }
                column.ground = Math.min(column.ground, water + 1 + Math.trunc(f(distance * 1.5)));
                if (aboveLakes) column.ground = Math.max(column.ground, water - Math.trunc(distance));
            }
            if (column.ground < WATER) column.water = WATER;
            return column;
        }

        settle(column, sides) {
            const result = {...column};
            let highest = 0, hasLower = false;
            for (const side of sides) {
                highest = Math.max(highest, side.water);
                hasLower = hasLower || (side.water !== 0 && side.water < column.water);
            }
            if (column.water === 0) {
                result.ground = Math.max(column.ground, highest);
                return result;
            }
            if (highest > column.water) result.fall = highest;
            if (column.water > WATER && !hasLower) result.ground = column.water - 2;
            return result;
        }

        // земля й вода 16x16 стовпчиків і дерева, що ростуть у цьому чанку
        chunk(cx, cz) {
            const key = cx + ',' + cz;
            const ready = this.chunks.get(key);
            if (ready) return ready;
            if (this.chunks.size > 600) this.chunks.clear();

            const rivers = this.riversNear(cx, cz);
            const wide = SIZE + 2, rough = [];
            for (let x = -1; x <= SIZE; ++x) {
                for (let z = -1; z <= SIZE; ++z) rough.push(this.rough(cx * SIZE + x, cz * SIZE + z, rivers));
            }
            const columns = [];
            for (let x = 1; x <= SIZE; ++x) {
                for (let z = 1; z <= SIZE; ++z) {
                    const at = x * wide + z;
                    columns.push(this.settle(rough[at], [rough[at - wide], rough[at + wide], rough[at - 1], rough[at + 1]]));
                }
            }
            const chunk = {columns, trees: this.trees(cx, cz, columns)};
            this.chunks.set(key, chunk);
            return chunk;
        }

        trees(cx, cz, columns) {
            const trees = [];
            const random = new Random(chunkSeed(cx, cz, this.seed + 3));
            for (let i = 0; i < 10; ++i) {
                const dx = Math.trunc(random.between(0, SIZE)), dz = Math.trunc(random.between(0, SIZE));
                const x = cx * SIZE + dx, z = cz * SIZE + dz;
                const luck = random.unit();
                const birch = random.unit() < f(0.2);
                const height = Math.trunc(random.between(4, 7)) + (birch ? 1 : 0);
                const forest = Math.max(f(f(noise(this.seed + 4, x, z, 5) - 0.5) * 2.5), f(0.02));
                const nearSpawn = Math.abs(x - SPAWN) < 12 && Math.abs(z - SPAWN) < 12;
                if (luck >= forest || nearSpawn ||
                    trees.some(t => Math.abs(t.x - x) < 3 && Math.abs(t.z - z) < 3)) continue;
                const column = columns[dx * SIZE + dz];
                if (column.ground > WATER + 1 && column.water === 0) {
                    trees.push({x, y: column.ground + 1, z, height, birch});
                }
            }
            return trees;
        }

        column(x, z) {
            const c = this.chunk(x >> 4, z >> 4).columns[(x & 15) * SIZE + (z & 15)];
            return {bottom: 0, top: c.ground, water: c.water, fall: c.fall};
        }

        // y росте вгору; верхній блок стовпчика має y === column.top
        block(column, y) {
            if (y === 0) return 'bedrock';
            const beach = column.top <= WATER + 1;
            if (y === column.top) return beach ? 'sand' : column.water ? 'gravel' : 'grass';
            if (y >= column.top - 3) return beach ? 'sand' : 'dirt';
            return 'stone';
        }

        // листя й колоди всіх дерев, що дістають до прямокутника
        treeBlocks(fromX, fromZ, size, visit) {
            for (let cx = (fromX - 2) >> 4; cx <= (fromX + size + 1) >> 4; ++cx) {
                for (let cz = (fromZ - 2) >> 4; cz <= (fromZ + size + 1) >> 4; ++cz) {
                    for (const tree of this.chunk(cx, cz).trees) {
                        const random = new Random(chunkSeed(tree.x, tree.z, tree.height));
                        const crown = tree.y + tree.height - 3;
                        const leaves = tree.birch ? 'birchLeaves' : 'leaves';
                        for (let layer = 0; layer < 4; ++layer) {
                            const r = layer < 2 ? 2 : 1;
                            for (let dx = -r; dx <= r; ++dx) {
                                for (let dz = -r; dz <= r; ++dz) {
                                    const corner = Math.abs(dx) === r && Math.abs(dz) === r;
                                    if (corner && (layer === 3 || random.unit() < 0.5)) continue;
                                    visit(tree.x + dx, crown + layer, tree.z + dz, leaves);
                                }
                            }
                        }
                        for (let i = 0; i < tree.height; ++i) visit(tree.x, tree.y + i, tree.z, tree.birch ? 'birch' : 'log');
                    }
                }
            }
        }

        // кулі руди з жил, що належать чанку
        balls(cx, cz) {
            const key = cx + ',' + cz;
            const ready = this.veins.get(key);
            if (ready) return ready;
            if (this.veins.size > 600) this.veins.clear();
            const random = new Random(chunkSeed(cx, cz, this.seed));
            const balls = [];
            for (const ore of ORES) {
                for (let v = 0; v < ore.veins; ++v) {
                    const half = ore.size / 8;
                    const x = cx * SIZE + random.between(0, SIZE);
                    const y = random.between(ore.minY, ore.maxY);
                    const z = cz * SIZE + random.between(0, SIZE);
                    const dx = random.between(-half, half), dy = random.between(-2, 2), dz = random.between(-half, half);
                    for (let i = 0; i < ore.size; ++i) {
                        const t = i / ore.size * 2 - 1;
                        const radius = 0.5 + (2 - t * t) * random.unit() * ore.size / 32;
                        balls.push({x: x + dx * t, y: y + dy * t, z: z + dz * t, radius, block: ore.block});
                    }
                }
            }
            this.veins.set(key, balls);
            return balls;
        }

        // руда лише на двох зрізах, які видно: x = cutX і z = cutZ
        cutOres(fromX, fromZ, cutX, cutZ, visit) {
            const onCut = (cx, cz) => {
                for (const b of this.balls(cx, cz)) {
                    const r2 = b.radius * b.radius;
                    const span = c => [Math.floor(c - b.radius), Math.floor(c + b.radius)];
                    const [y0, y1] = span(b.y);
                    for (const alongX of [true, false]) {
                        const off = alongX ? cutZ + 0.5 - b.z : cutX + 0.5 - b.x;
                        if (off * off >= r2) continue;
                        const [a0, a1] = span(alongX ? b.x : b.z);
                        for (let a = a0; a <= a1; ++a) {
                            for (let y = y0; y <= y1; ++y) {
                                const da = a + 0.5 - (alongX ? b.x : b.z), dy = y + 0.5 - b.y;
                                if (off * off + da * da + dy * dy < r2) {
                                    alongX ? visit(a, y, cutZ, b.block) : visit(cutX, y, a, b.block);
                                }
                            }
                        }
                    }
                }
            };
            const lastX = cutX >> 4, lastZ = cutZ >> 4;
            for (let cx = (fromX >> 4) - 1; cx <= lastX + 1; ++cx) {
                for (let cz = (fromZ >> 4) - 1; cz <= lastZ + 1; ++cz) {
                    if (cx >= lastX - 1 || cz >= lastZ - 1) onCut(cx, cz);
                }
            }
        }
    }

    const CELL = 48;
    const mix = value => {
        value = ((value ^ (value >> 30n)) * 0xBF58476D1CE4E5B9n) & MASK;
        value = ((value ^ (value >> 27n)) * 0x94D049BB133111EBn) & MASK;
        return value ^ (value >> 31n);
    };

    class Islands {
        constructor(seed) {
            this.seed = seed >>> 0;
            this.floor = 48;
            this.cells = new Map();
        }

        island(cellX, cellZ) {
            const key = cellX + ',' + cellZ;
            if (this.cells.has(key)) return this.cells.get(key);
            let random = mix(((u32(cellX) << 32n) | u32(cellZ)) ^ mix(BigInt(this.seed) + 1n));
            const next = (from, to) => {
                random = mix((random + 0x9E3779B97F4A7C15n) & MASK);
                return from + Number(random % BigInt(to - from + 1));
            };
            const radius = next(8, 20);
            const x = cellX * CELL + next(radius, CELL - 1 - radius);
            const z = cellZ * CELL + next(radius, CELL - 1 - radius);
            const island = {x, z, y: next(70, 90), radius};
            this.cells.set(key, island);
            return island;
        }

        column(x, z) {
            const island = this.island(Math.floor(x / CELL), Math.floor(z / CELL));
            const inside = f(island.radius - f(Math.hypot(x - island.x, z - island.z)));
            if (inside <= 0) return null;
            const depth = 1 + Math.trunc(f(inside * f(0.8)));
            return {bottom: island.y - depth, top: island.y, water: 0, fall: 0};
        }

        block(column, y) {
            return y === column.top ? 'grass' : y >= column.top - 3 ? 'dirt' : 'stone';
        }
        treeBlocks() {}
        cutOres() {}
    }

    const api = {hills: Hills, islands: Islands};
    if (typeof module !== 'undefined') module.exports = api;
    else root.Goodrock = api;
})(this);
