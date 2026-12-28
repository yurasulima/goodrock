// Малює шматок світу з world.js кубиками в ізометрії, зі зрізом до бедроку.
(function () {
    'use strict';

    const COLORS = {
        grass: [111, 168, 66], dirt: [134, 94, 63], stone: [138, 141, 145], bedrock: [52, 53, 58],
        sand: [226, 208, 150], gravel: [142, 134, 130], coal: [47, 49, 54], iron: [222, 168, 132],
        log: [104, 78, 48], birch: [222, 219, 208], leaves: [66, 122, 50], birchLeaves: [122, 158, 74],
        water: [58, 128, 196], fall: [160, 205, 236],
    };
    // світло зліва: верх, ліва грань, права грань; далі те саме в тіні
    const LIGHT = [1.08, 0.86, 0.62, 0.8, 0.66, 0.52];
    const GRAIN = [0.95, 1, 1.03, 1.07];
    const PAINT = {};
    for (const [name, rgb] of Object.entries(COLORS)) {
        const alpha = name === 'water' ? 0.82 : 1;
        PAINT[name] = LIGHT.map(light => GRAIN.map(grain =>
            `rgba(${rgb.map(c => Math.min(255, Math.round(c * light * grain))).join()},${alpha})`));
    }
    const grainAt = (x, y, z) => {
        let h = Math.imul(x, 73856093) ^ Math.imul(y, 19349663) ^ Math.imul(z, 83492791);
        h = Math.imul(h ^ (h >>> 15), 2246822519);
        return (h ^ (h >>> 13)) & 3;
    };

    class Scene {
        // options: seed, generator, x, z, block (розмір у пікселях), max (блоків по стороні),
        //          size (стала сторона замість block і max),
        //          place(width, height) -> {center, top, bottom, width}, onMove(scene), clouds
        constructor(canvas, options) {
            Object.assign(this, options);
            this.canvas = canvas;
            this.context = canvas.getContext('2d');
            this.world = new Goodrock[this.generator](this.seed);
            this.resizing = new ResizeObserver(() => this.redraw());
            this.resizing.observe(canvas);
            this.listen();
        }

        show(generator, seed, x, z) {
            this.generator = generator;
            this.seed = seed;
            this.x = x;
            this.z = z;
            this.world = new Goodrock[generator](seed);
            this.redraw();
        }

        move(dx, dz) {
            this.x += dx;
            this.z += dz;
            this.redraw();
        }

        redraw() {
            if (this.waiting) return;
            this.waiting = true;
            requestAnimationFrame(() => {
                this.waiting = false;
                this.draw();
                if (this.onMove) this.onMove(this);
            });
        }

        listen() {
            const c = this.canvas;
            let last = null, restX = 0, restZ = 0;
            c.addEventListener('pointerdown', e => {
                last = [e.clientX, e.clientY];
                restX = restZ = 0;
                c.setPointerCapture(e.pointerId);
                c.classList.add('grabbed');
            });
            c.addEventListener('pointermove', e => {
                if (!last) return;
                const across = (e.clientX - last[0]) / this.unit, down = (e.clientY - last[1]) / this.unit * 2;
                last = [e.clientX, e.clientY];
                restX -= (across + down) / 2;
                restZ -= (down - across) / 2;
                const dx = Math.trunc(restX), dz = Math.trunc(restZ);
                restX -= dx;
                restZ -= dz;
                if (dx || dz) this.move(dx, dz);
            });
            for (const type of ['pointerup', 'pointercancel']) {
                c.addEventListener(type, () => { last = null; c.classList.remove('grabbed'); });
            }
            const KEYS = {ArrowLeft: [-4, 4], ArrowRight: [4, -4], ArrowUp: [-4, -4], ArrowDown: [4, 4]};
            c.addEventListener('keydown', e => {
                if (!KEYS[e.key]) return;
                e.preventDefault();
                this.move(...KEYS[e.key]);
            });
        }

        draw() {
            const {canvas, context: g, world} = this;
            const width = canvas.clientWidth, height = canvas.clientHeight;
            if (!width || !height) return;
            const ratio = Math.min(devicePixelRatio || 1, 2);
            canvas.width = Math.round(width * ratio);
            canvas.height = Math.round(height * ratio);
            const place = this.place(width, height);
            const n = this.size || Math.max(24, Math.min(this.max, Math.floor(place.width / (2 * this.block))));
            const block = this.size ? place.width / (2 * n) : this.block;
            const fromX = this.x - (n >> 1), fromZ = this.z - (n >> 1);
            const floor = world.floor;

            // стовпчики з полем в один блок: треба знати, що за краєм
            const columns = new Array(n * n), roof = new Int16Array(n * n).fill(-1);
            let reach = 0;
            for (let i = 0; i < n; ++i) {
                for (let j = 0; j < n; ++j) {
                    const c = world.column(fromX + i, fromZ + j);
                    columns[i * n + j] = c;
                    if (!c) continue;
                    const top = Math.max(c.top, c.water, c.fall);
                    roof[i * n + j] = top;
                    reach = Math.max(reach, i + j < n ? top - floor - (i + j) * 0.5 : 0);
                }
            }
            const trees = new Map();
            world.treeBlocks(fromX, fromZ, n, (x, y, z, block) => {
                const i = x - fromX, j = z - fromZ;
                if (i < 0 || j < 0 || i >= n || j >= n) return;
                const at = i * n + j;
                if (y <= columns[at].top) return;
                if (!trees.has(at)) trees.set(at, new Map());
                const here = trees.get(at);
                if (!here.has(y) || block === 'log' || block === 'birch') here.set(y, block);
                roof[at] = Math.max(roof[at], y);
                reach = Math.max(reach, y - floor - (i + j) * 0.5);
            });
            const ores = new Map();
            const lastX = fromX + n - 1, lastZ = fromZ + n - 1;
            world.cutOres(fromX, fromZ, lastX, lastZ, (x, y, z, block) => {
                const key = x + ',' + y + ',' + z;
                if (!ores.has(key)) ores.set(key, block);
            });

            // високі гори не мають вилазити за верх: тоді все трохи меншає
            const a = Math.min(block, (place.bottom - place.top) / (n + reach + 2)) * ratio;
            this.unit = a / ratio;
            const half = a / 2;
            const ox = place.center * ratio, oy = place.bottom * ratio - n * a;
            const seam = 0.6;

            g.clearRect(0, 0, canvas.width, canvas.height);
            if (this.clouds) this.drawClouds(g, canvas.width, canvas.height, ratio, place);

            const quad = (paint, x1, y1, x2, y2, x3, y3, x4, y4) => {
                g.fillStyle = paint;
                g.beginPath();
                g.moveTo(x1, y1);
                g.lineTo(x2, y2);
                g.lineTo(x3, y3);
                g.lineTo(x4, y4);
                g.fill();
            };
            const roofAt = (i, j) => (i < n && j < n ? roof[i * n + j] : -1);
            // тінь: чи стоїть щось вище на шляху до сонця
            const shaded = (i, j, y) => {
                for (let k = 1; k < 14; ++k) {
                    if (i - k < 0 || j + k >= n) return false;
                    if (roof[(i - k) * n + j + k] > y + k * 0.9) return true;
                }
                return false;
            };

            for (let i = 0; i < n; ++i) {
                for (let j = 0; j < n; ++j) {
                    const at = i * n + j, c = columns[at];
                    if (!c) continue;
                    const wx = fromX + i, wz = fromZ + j;
                    const sx = ox + (i - j) * a, sy = oy + (i + j) * half;
                    const top = (name, y, dark, drop = 0) => {
                        const Y = sy - (y + 1 - floor) * a + drop;
                        quad(PAINT[name][dark ? 3 : 0][grainAt(wx, y, wz)],
                            sx, Y - seam, sx + a + seam, Y + half, sx, Y + a + seam, sx - a - seam, Y + half);
                    };
                    const left = (name, y, dark, tall = 1) => {
                        const Y = sy - (y + 1 - floor) * a + a * (1 - tall);
                        quad(PAINT[name][dark ? 4 : 1][grainAt(wx, y, wz)],
                            sx - a, Y + half, sx, Y + a, sx, Y + a + a * tall + seam, sx - a, Y + half + a * tall + seam);
                    };
                    const right = (name, y, dark, tall = 1) => {
                        const Y = sy - (y + 1 - floor) * a + a * (1 - tall);
                        quad(PAINT[name][dark ? 5 : 2][grainAt(wx, y, wz)],
                            sx, Y + a, sx + a, Y + half, sx + a, Y + half + a * tall + seam, sx, Y + a + a * tall + seam);
                    };
                    const hides = (column, y) => column && y >= column.bottom && y <= column.top;
                    const front = j + 1 < n ? columns[at + 1] : null, side = i + 1 < n ? columns[at + n] : null;
                    const dark = shaded(i, j, Math.max(c.top, c.water));

                    // земля: лише ті блоки, чию грань видно
                    for (let y = Math.max(c.bottom, floor); y <= c.top; ++y) {
                        const showLeft = !hides(front, y), showRight = !hides(side, y);
                        if (!showLeft && !showRight) continue;
                        const name = world.block(c, y);
                        const onCut = i === n - 1 || j === n - 1;
                        const ore = name === 'stone' && onCut ? ores.get(wx + ',' + y + ',' + wz) : null;
                        const look = name === 'grass' ? 'dirt' : ore || name;
                        if (showLeft) left(look, y, dark && !onCut);
                        if (showRight) right(look, y, dark && !onCut);
                        if (name === 'grass') {
                            const lip = sy - (y + 1 - floor) * a;
                            if (showLeft) quad(PAINT.grass[dark ? 4 : 1][1], sx - a, lip + half, sx, lip + a, sx, lip + a * 1.35, sx - a, lip + half + a * 0.35);
                            if (showRight) quad(PAINT.grass[dark ? 5 : 2][1], sx, lip + a, sx + a, lip + half, sx + a, lip + half + a * 0.35, sx, lip + a * 1.35);
                        }
                    }
                    top(world.block(c, c.top), c.top, dark);

                    if (c.water) {
                        for (let y = c.top + 1; y <= c.water; ++y) {
                            const tall = y === c.water ? 0.85 : 1;
                            if (!front || Math.max(front.top, front.water, front.fall) < y) left('water', y, dark, tall);
                            if (!side || Math.max(side.top, side.water, side.fall) < y) right('water', y, dark, tall);
                        }
                        top('water', c.water, dark, a * 0.15);
                        for (let y = c.water + 1; y <= c.fall; ++y) {
                            left('fall', y, dark);
                            right('fall', y, dark);
                            if (y === c.fall) top('fall', y, dark);
                        }
                    }

                    const tree = trees.get(at);
                    if (tree) {
                        for (const y of [...tree.keys()].sort((p, q) => p - q)) {
                            const name = tree.get(y), shade = shaded(i, j, y);
                            if (roofAt(i, j + 1) < y || !trees.get(at + 1)?.has(y)) left(name, y, shade);
                            if (roofAt(i + 1, j) < y || !trees.get(at + n)?.has(y)) right(name, y, shade);
                            if (!tree.has(y + 1)) top(name, y, shade);
                        }
                    }
                }
            }
        }

        drawClouds(g, width, height, ratio, place) {
            const size = 15 * ratio;
            const slab = (x, y, cells) => {
                for (const [i, j] of cells) {
                    const sx = x + (i - j) * size, sy = y + (i + j) * size / 2;
                    g.fillStyle = '#c3dcea';
                    g.fillRect(sx - size, sy + size / 2, size * 2, size * 0.55);
                    g.beginPath();
                    g.moveTo(sx - size, sy + size * 1.05);
                    g.lineTo(sx, sy + size * 1.55);
                    g.lineTo(sx + size, sy + size * 1.05);
                    g.fill();
                }
                g.fillStyle = '#f7fbfd';
                for (const [i, j] of cells) {
                    const sx = x + (i - j) * size, sy = y + (i + j) * size / 2;
                    g.beginPath();
                    g.moveTo(sx, sy - 0.6);
                    g.lineTo(sx + size + 0.6, sy + size / 2);
                    g.lineTo(sx, sy + size + 0.6);
                    g.lineTo(sx - size - 0.6, sy + size / 2);
                    g.fill();
                }
            };
            const LONG = [[0, 0], [1, 0], [2, 0], [3, 0], [1, 1], [2, 1], [3, 1], [4, 1], [2, 2], [3, 2]];
            const SMALL = [[0, 0], [1, 0], [0, 1], [1, 1], [2, 1], [0, 2]];
            const center = place.center * ratio, top = place.top * ratio;
            const spread = Math.min(place.width * ratio, width) / 2;
            slab(center - spread * 0.72, top + 70 * ratio, LONG);
            slab(center + spread * 0.7, top + 64 * ratio, SMALL);
        }
    }

    // ---- перший екран ----
    const hero = document.getElementById('world');
    const intro = document.getElementById('intro');
    const seedInput = document.getElementById('seed');
    const where = document.getElementById('where');
    const START = {seed: 111, x: 432, z: -24};
    const scene = new Scene(hero, {
        generator: 'hills', ...START, block: 6, max: 84, clouds: true,
        place(width, height) {
            const box = hero.getBoundingClientRect(), text = intro.getBoundingClientRect();
            if (width >= 900) {
                const from = text.right - box.left + 8;
                return {center: (from + width) / 2, top: 28, bottom: height - 54, width: width - from - 16};
            }
            return {center: width / 2, top: text.bottom - box.top + 16, bottom: height - 40, width: width - 24};
        },
        onMove(s) { where.textContent = `x ${s.x}, z ${s.z}`; },
    });
    const readSeed = () => {
        const seed = Number(seedInput.value.trim());
        const good = seedInput.value.trim() !== '' && Number.isInteger(seed) && seed >= 0 && seed <= 4294967295;
        seedInput.setAttribute('aria-invalid', String(!good));
        if (good) scene.show('hills', seed, seed === START.seed ? START.x : 0, seed === START.seed ? START.z : 0);
    };
    document.getElementById('seed-form').addEventListener('submit', e => { e.preventDefault(); readSeed(); });
    document.getElementById('random').addEventListener('click', () => {
        seedInput.value = Math.floor(Math.random() * 4294967296);
        readSeed();
    });

    new Scene(document.getElementById('islands'), {
        generator: 'islands', seed: 111, x: 0, z: 0, size: 96, // рівно 2x2 острови
        place: (width, height) => ({center: width / 2, top: 8, bottom: height + 24, width: width * 1.12}),
    });

    // ---- кнопки «копіювати» ----
    for (const button of document.querySelectorAll('button[data-copy]')) {
        const label = button.textContent;
        button.addEventListener('click', async () => {
            const text = document.getElementById(button.dataset.copy).textContent;
            try {
                await navigator.clipboard.writeText(text);
                button.textContent = button.dataset.done;
            } catch {
                getSelection().selectAllChildren(document.getElementById(button.dataset.copy));
            }
            setTimeout(() => { button.textContent = label; }, 1600);
        });
    }
})();
