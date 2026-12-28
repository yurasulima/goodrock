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
    const pack = ([r, g, b], alpha = 1) => {
        const byte = c => Math.round(Math.min(255, c) * alpha);
        return ((Math.round(alpha * 255) << 24) | (byte(b) << 16) | (byte(g) << 8) | byte(r)) >>> 0;
    };
    const PAINT = {};
    for (const [name, rgb] of Object.entries(COLORS)) {
        const alpha = name === 'water' ? 0.82 : 1;
        PAINT[name] = LIGHT.map(light => GRAIN.map(grain => pack(rgb.map(c => c * light * grain), alpha)));
    }
    const grainAt = (x, y, z) => {
        let h = Math.imul(x, 73856093) ^ Math.imul(y, 19349663) ^ Math.imul(z, 83492791);
        h = Math.imul(h ^ (h >>> 15), 2246822519);
        return (h ^ (h >>> 13)) & 3;
    };

    // Збирає чотирикутники в один буфер і малює їх за раз, від дальніх до ближніх.
    // Координати в блоках, а не в пікселях: тоді спільні вершини сусідніх граней однакові
    // до біта, і між гранями не лишається щілин. Немає WebGL2: малює звичайний canvas
    class Painter {
        constructor(canvas) {
            this.canvas = canvas;
            this.reserve(1 << 14);
            this.gl = canvas.getContext('webgl2', {antialias: true});
            if (!this.gl) {
                this.flat = canvas.getContext('2d');
                return;
            }
            this.prepare();
            canvas.addEventListener('webglcontextlost', e => e.preventDefault());
        }

        prepare() {
            const gl = this.gl, program = gl.createProgram();
            const add = (type, source) => {
                const shader = gl.createShader(type);
                gl.shaderSource(shader, source);
                gl.compileShader(shader);
                gl.attachShader(program, shader);
            };
            add(gl.VERTEX_SHADER, `#version 300 es
                layout(location = 0) in vec2 at;
                layout(location = 1) in vec4 paint;
                uniform vec3 view; // зсув і розмір блока в пікселях
                uniform vec2 size;
                out vec4 color;
                void main() {
                    vec2 p = (view.xy + at * view.z) / size * 2.0 - 1.0;
                    gl_Position = vec4(p.x, -p.y, 0.0, 1.0);
                    color = paint;
                }`);
            add(gl.FRAGMENT_SHADER, `#version 300 es
                precision mediump float;
                in vec4 color;
                out vec4 result;
                void main() { result = color; }`);
            gl.linkProgram(program);
            gl.useProgram(program);
            this.view = gl.getUniformLocation(program, 'view');
            this.size = gl.getUniformLocation(program, 'size');
            gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
            gl.enableVertexAttribArray(0);
            gl.enableVertexAttribArray(1);
            gl.vertexAttribPointer(0, 2, gl.FLOAT, false, 12, 0);
            gl.vertexAttribPointer(1, 4, gl.UNSIGNED_BYTE, true, 12, 8);
            gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, gl.createBuffer());
            gl.enable(gl.BLEND);
            gl.blendFunc(gl.ONE, gl.ONE_MINUS_SRC_ALPHA);
            this.indexed = 0;
        }

        reserve(quads) {
            const old = this.floats;
            this.room = quads;
            this.floats = new Float32Array(quads * 12);
            this.colors = new Uint32Array(this.floats.buffer);
            if (old) this.colors.set(new Uint32Array(old.buffer));
        }

        begin(width, height) {
            if (this.canvas.width !== width || this.canvas.height !== height) {
                this.canvas.width = width;
                this.canvas.height = height;
            }
            this.count = 0;
            this.layers = [];
        }

        // усе, що додано після цього, стоїть у точці x, y і має блок такого розміру
        layer(x, y, scale) {
            this.layers.push({x, y, scale, from: this.count});
        }

        quad(paint, x1, y1, x2, y2, x3, y3, x4, y4) {
            if (this.count === this.room) this.reserve(this.room * 2);
            const f = this.floats, c = this.colors;
            const k = this.count++ * 12;
            f[k] = x1; f[k + 1] = y1; c[k + 2] = paint;
            f[k + 3] = x2; f[k + 4] = y2; c[k + 5] = paint;
            f[k + 6] = x3; f[k + 7] = y3; c[k + 8] = paint;
            f[k + 9] = x4; f[k + 10] = y4; c[k + 11] = paint;
        }

        end() {
            const {canvas, gl} = this;
            const until = i => (i + 1 < this.layers.length ? this.layers[i + 1].from : this.count);
            if (!gl) {
                this.endFlat(until);
                return;
            }
            if (gl.isContextLost()) return;
            gl.viewport(0, 0, canvas.width, canvas.height);
            gl.clearColor(0, 0, 0, 0);
            gl.clear(gl.COLOR_BUFFER_BIT);
            gl.uniform2f(this.size, canvas.width, canvas.height);
            gl.bufferData(gl.ARRAY_BUFFER, this.floats.subarray(0, this.count * 12), gl.DYNAMIC_DRAW);
            if (this.indexed < this.count) {
                const index = new Uint32Array(this.room * 6);
                for (let q = 0, k = 0; q < this.room; ++q) {
                    const v = q * 4;
                    index[k++] = v; index[k++] = v + 1; index[k++] = v + 2;
                    index[k++] = v; index[k++] = v + 2; index[k++] = v + 3;
                }
                gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, index, gl.STATIC_DRAW);
                this.indexed = this.room;
            }
            this.layers.forEach((layer, i) => {
                gl.uniform3f(this.view, layer.x, layer.y, layer.scale);
                gl.drawElements(gl.TRIANGLES, (until(i) - layer.from) * 6, gl.UNSIGNED_INT, layer.from * 24);
            });
        }

        endFlat(until) {
            const g = this.flat, f = this.floats, c = this.colors;
            g.clearRect(0, 0, this.canvas.width, this.canvas.height);
            this.layers.forEach((layer, i) => {
                for (let q = layer.from; q < until(i); ++q) {
                    const k = q * 12, paint = c[k + 2], alpha = paint >>> 24;
                    const part = shift => Math.round(((paint >>> shift) & 255) * 255 / alpha);
                    g.fillStyle = g.strokeStyle = `rgba(${part(0)},${part(8)},${part(16)},${alpha / 255})`;
                    g.beginPath();
                    for (let v = 0; v < 12; v += 3) g.lineTo(layer.x + f[k + v] * layer.scale, layer.y + f[k + v + 1] * layer.scale);
                    g.closePath();
                    g.fill();
                    if (alpha === 255) g.stroke(); // закриває щілини між гранями
                }
            });
        }
    }

    class Scene {
        // options: seed, generator, x, z, block (розмір у пікселях), max (блоків по стороні),
        //          size (стала сторона замість block і max),
        //          place(width, height) -> {center, top, bottom, width}, onMove(scene), clouds
        constructor(canvas, options) {
            Object.assign(this, options);
            this.canvas = canvas;
            this.painter = new Painter(canvas);
            canvas.addEventListener('webglcontextrestored', () => {
                this.painter.prepare();
                this.redraw();
            });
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
            const {canvas, painter, world} = this;
            const width = canvas.clientWidth, height = canvas.clientHeight;
            if (!width || !height) return;
            const ratio = Math.min(devicePixelRatio || 1, 2);
            painter.begin(Math.round(width * ratio), Math.round(height * ratio));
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
            if (this.clouds) this.drawClouds(ratio, place);
            painter.layer(place.center * ratio, place.bottom * ratio - n * a, a);
            const quad = painter.quad.bind(painter);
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
                    const sx = i - j, sy = (i + j) / 2 + floor - 1; // верх блока y лежить на sy - y
                    const top = (name, y, dark, drop = 0) => {
                        const Y = sy - y + drop;
                        quad(PAINT[name][dark ? 3 : 0][grainAt(wx, y, wz)],
                            sx, Y, sx + 1, Y + 0.5, sx, Y + 1, sx - 1, Y + 0.5);
                    };
                    const left = (name, y, dark, tall = 1) => {
                        const Y = sy - y + 1 - tall;
                        quad(PAINT[name][dark ? 4 : 1][grainAt(wx, y, wz)],
                            sx - 1, Y + 0.5, sx, Y + 1, sx, sy - y + 2, sx - 1, sy - y + 1.5);
                    };
                    const right = (name, y, dark, tall = 1) => {
                        const Y = sy - y + 1 - tall;
                        quad(PAINT[name][dark ? 5 : 2][grainAt(wx, y, wz)],
                            sx, Y + 1, sx + 1, Y + 0.5, sx + 1, sy - y + 1.5, sx, sy - y + 2);
                    };
                    const hides = (column, y) => column && y >= column.bottom && y <= column.top;
                    const front = j + 1 < n ? columns[at + 1] : null, side = i + 1 < n ? columns[at + n] : null;
                    const dark = shaded(i, j, Math.max(c.top, c.water));

                    // земля: лише ті блоки, чию грань видно; що нижче за обох сусідів, те закрите
                    const buried = front && side && front.bottom <= c.bottom && side.bottom <= c.bottom;
                    const lowest = Math.max(c.bottom, floor, buried ? Math.min(front.top, side.top) + 1 : floor);
                    for (let y = lowest; y <= c.top; ++y) {
                        const showLeft = !hides(front, y), showRight = !hides(side, y);
                        if (!showLeft && !showRight) continue;
                        const name = world.block(c, y);
                        const onCut = i === n - 1 || j === n - 1;
                        const ore = name === 'stone' && onCut ? ores.get(wx + ',' + y + ',' + wz) : null;
                        const look = name === 'grass' ? 'dirt' : ore || name;
                        if (showLeft) left(look, y, dark && !onCut);
                        if (showRight) right(look, y, dark && !onCut);
                        if (name === 'grass') {
                            const lip = sy - y;
                            if (showLeft) quad(PAINT.grass[dark ? 4 : 1][1], sx - 1, lip + 0.5, sx, lip + 1, sx, lip + 1.35, sx - 1, lip + 0.85);
                            if (showRight) quad(PAINT.grass[dark ? 5 : 2][1], sx, lip + 1, sx + 1, lip + 0.5, sx + 1, lip + 0.85, sx, lip + 1.35);
                        }
                    }
                    top(world.block(c, c.top), c.top, dark);

                    if (c.water) {
                        for (let y = c.top + 1; y <= c.water; ++y) {
                            const tall = y === c.water ? 0.85 : 1;
                            if (!front || Math.max(front.top, front.water, front.fall) < y) left('water', y, dark, tall);
                            if (!side || Math.max(side.top, side.water, side.fall) < y) right('water', y, dark, tall);
                        }
                        top('water', c.water, dark, 0.15);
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
            painter.end();
        }

        drawClouds(ratio, place) {
            const {painter} = this, size = 15 * ratio;
            const SHADE = pack([195, 220, 234]), WHITE = pack([247, 251, 253]);
            const slab = (x, y, cells) => {
                painter.layer(x, y, size);
                for (const [i, j] of cells) {
                    const sx = i - j, sy = (i + j) / 2;
                    painter.quad(SHADE, sx - 1, sy + 0.5, sx, sy + 1, sx, sy + 1.55, sx - 1, sy + 1.05);
                    painter.quad(SHADE, sx, sy + 1, sx + 1, sy + 0.5, sx + 1, sy + 1.05, sx, sy + 1.55);
                }
                for (const [i, j] of cells) {
                    const sx = i - j, sy = (i + j) / 2;
                    painter.quad(WHITE, sx, sy, sx + 1, sy + 0.5, sx, sy + 1, sx - 1, sy + 0.5);
                }
            };
            const LONG = [[0, 0], [1, 0], [2, 0], [3, 0], [1, 1], [2, 1], [3, 1], [4, 1], [2, 2], [3, 2]];
            const SMALL = [[0, 0], [1, 0], [0, 1], [1, 1], [2, 1], [0, 2]];
            const center = place.center * ratio, top = place.top * ratio;
            const spread = Math.min(place.width, this.canvas.clientWidth) * ratio / 2;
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
