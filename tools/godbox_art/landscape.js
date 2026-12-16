// GODBOX world map. The fixed seed keeps all terrain identical across eras.
'use strict';
let g;
const R = Math.round,
  F = Math.floor,
  S = Math.sin,
  C = Math.cos,
  PI = Math.PI,
  TAU = 2 * PI;
const clamp = (x, a, b) => Math.max(a, Math.min(b, x));
let seed = 175;
function rnd() {
  seed = (Math.imul(1664525, seed) + 1013904223) >>> 0;
  return seed / 4294967296;
}
const ri = (n) => F(rnd() * n),
  pick = (a) => a[ri(a.length)];
function p(x, y, w, h, c) {
  g.fillStyle = c;
  g.fillRect(R(x), R(y), R(w), R(h));
}
function o(x, y, r, s, c) {
  for (let i = -s; i <= s; i++) {
    let j = R(r * Math.sqrt(1 - (i / (s + 0.25)) ** 2));
    p(x - j, y + i, 2 * j + 1, 1, c);
  }
}
function l(x, y, u, v, c, n = 1) {
  let j = Math.max(1, R(Math.max(Math.abs(u - x), Math.abs(v - y))));
  for (let i = 0; i <= j; i++) p(x + ((u - x) * i) / j, y + ((v - y) * i) / j, n, n, c);
}
function pts(x, y, colors, rows) {
  gbPixels(g, R(x), R(y), rows, colors);
}
function sparkle(x, y, c, s = 2) {
  p(x - s, y, 2 * s + 1, 1, c);
  p(x, y - s, 1, 2 * s + 1, c);
}
const b = '#432e38',
  dk = '#233e3f',
  sh = '#396c4d',
  darkWood = '#754337',
  wood = '#b26b3f',
  tan = '#e3a35b',
  light = '#ffe298',
  cream = '#fff1bf';
function shadow(x, y, w, h) {
  o(x + 2, y, w, h, '#34704485');
}
function pixelBox(x, y, w, h, c, q = 3) {
  for (let i = 0; i < q; i++)
    p(x + q - i, y + i, w - (q - i) * 2, 1, c), p(x + q - i, y + h - i - 1, w - (q - i) * 2, 1, c);
  p(x, y + q, w, h - 2 * q, c);
}
function circleField(x, y, u, v, w, h) {
  return (1 - Math.hypot((x - u) / w, (y - v) / h)) * Math.min(w, h);
}
const landParts = [
  [112, 136, 119, 97],
  [62, 100, 65, 50],
  [167, 105, 73, 60],
  [166, 170, 82, 74],
  [69, 177, 83, 69],
  [70, 220, 49, 36],
  [162, 215, 34, 27],
  [207, 170, 65, 39],
  [12, 155, 35, 60],
  [204, 76, 35, 24],
];
function coast(x, y) {
  let d = -300;
  for (let t of landParts) d = Math.max(d, circleField(x, y, ...t));
  return (
    d +
    2.7 * S(y * 0.17 + x * 0.1) +
    1.5 * C(x * 0.26 - y * 0.15) +
    0.7 * S(y * 0.46 + x * 0.42) +
    0.5 * C(y * 1.17 + x * 0.63)
  );
}
const river = (y) => 119 + 11 * S((y - 64) * 0.044) + 7 * S((y - 68) * 0.086) + 0.19 * Math.max(0, y - 175);
const distRiver = (x, y) =>
  Math.abs(x - river(y)) -
  8.6 -
  1.2 * C(y * 0.11) -
  0.65 * S(y * 0.3) -
  0.38 * S(y * 0.8) -
  Math.max(0, y - 209) * 0.16;
const dry = (x, y) => Math.min(coast(x, y), distRiver(x, y));
const roads = [
  [
    [65, 116],
    [65, 128],
    [82, 150],
    [116, 150],
    [158, 150],
    [184, 149],
    [205, 156],
    [239, 156],
  ],
  [
    [0, 160],
    [45, 160],
    [80, 151],
    [83, 183],
    [68, 199],
    [68, 223],
    [77, 239],
    [77, 253],
  ],
  [
    [44, 193],
    [57, 198],
    [77, 197],
  ],
  [
    [172, 116],
    [172, 132],
    [159, 150],
    [153, 176],
    [166, 198],
    [191, 199],
    [209, 215],
  ],
];
function roadDist(x, y) {
  let d = 50;
  for (let rd of roads)
    for (let i = 1; i < rd.length; i++) {
      let [a, b] = rd[i - 1],
        [u, v] = rd[i],
        m = u - a,
        n = v - b;
      let f = clamp(((x - a) * m + (y - b) * n) / (m * m + n * n), 0, 1);
      d = Math.min(d, Math.hypot(x - a - f * m, y - b - f * n));
    }
  return d + 0.42 * S(y + x * 0.91) + 0.5 * C(x * 0.69 - y * 0.44) + 0.7 * S(x * 0.15 + y * 0.24);
}
function map() {
  for (let y = 0; y < 320; y++)
    for (let x = 0; x < 240; x++) {
      let k = coast(x, y),
        r = distRiver(x, y),
        d = Math.min(k, r),
        c;
      if (d < 0) {
        const q = d + 1.8 * S(x * 0.11 + y * 0.06) + 0.9 * S(0.65 * y + x * 0.27),
          near = r < k;
        c =
          q < -24
            ? '#247da9'
            : q < -15
              ? '#218eb6'
              : q < -9
                ? '#259fc1'
                : q < -5
                  ? '#31b4c4'
                  : q < -1
                    ? '#51cfc9'
                    : '#8ae2cd';
        if (near && d > -12) c = d > -2 ? '#227f94' : d > -5 ? '#37b9c1' : '#269fb7';
        if (!near && d > -1.4) c = '#fff6cb';
        if (d < -2 && rnd() < 0.012) {
          rnd();
          rnd();
        } // Reserve the two wave draws for the seeded grass pattern.
        if (rnd() < 0.012) c = pick(['#89e6d8', '#d3f7dd', '#5dd1d1']);
      } else {
        const path = roadDist(x, y),
          a =
            2 * S(x * 0.08 + y * 0.16) +
            1.5 * C(x * 0.19 - y * 0.09) +
            0.51 * C(x * 0.46 + y * 0.53) +
            0.4 * S(y * 1.3 + x);
        let bank = r < k;
        c = a < -2.8 ? '#73b652' : a < -0.6 ? '#83c352' : a < 2.3 ? '#90cb55' : '#9ed458';
        if (path < 6.1)
          c = path > 5.1 ? '#a6c756' : path > 4.3 ? '#c6b95f' : path > 3.2 ? '#eabc72' : '#f2d087';
        if (!bank && d < 10)
          c =
            d < 1
              ? '#d5a368'
              : d < 5.8
                ? '#f9db92'
                : d < 6.8
                  ? '#eab773'
                  : d < 8
                    ? '#985848'
                    : d < 9
                      ? '#c57c49'
                      : '#5e9d48';
        if (bank && d < 4) c = d < 1 ? '#4b5450' : d < 2 ? '#996444' : d < 3 ? '#cd9655' : '#549743';
      }
      p(x, y, 1, 1, c);
    }
  for (let i = 0; i < 2500; i++) {
    let x = ri(240),
      y = ri(260),
      d = dry(x, y);
    if (d < 3) continue;
    if (coast(x, y) < 8) {
      p(x, y, 1 + ri(3), 1, pick(['#ffeab5', '#dfac67', '#f1c881']));
      continue;
    }
    if (roadDist(x, y) < 4.8) {
      p(x, y, ri(3) + 1, 1, pick(['#fbe69a', '#e4a966', '#f2c07b']));
      continue;
    }
    let c = pick(['#b3de61', '#c4e96a', '#66ad46', '#6fb749', '#a9d857']);
    p(x, y, 1 + ri(3), 1, c);
    if (rnd() < 0.26) {
      p(x - 1, y - 1, 1, 1, c);
      p(x + 1, y - 2, 1, 2, c);
    }
  }
  for (let j = 0; j < 80; j++) {
    let x = ri(240),
      y = ri(247);
    if (dry(x, y) < 6 || roadDist(x, y) < 6) continue;
    let col = pick(['#fff4bc', '#ff8261', '#ffeb6d', '#ffd8cf']);
    for (let a = 0; a <= ri(4); a++) {
      let u = x + ri(6),
        v = y + ri(5);
      p(u, v, 1, 2, '#579949');
      p(u - 1, v - 1, 2, 1, col);
      p(u, v - 2, 1, 1, cream);
    }
  }
}
function rock(x, y, m = 1) {
  g.save();
  g.translate(x, y);
  g.scale(m, m);
  pts(-5, -6, { A: '#414557', B: '#766c73', C: '#aba48a', D: '#e5d6a0' }, [
    '...AAAA...',
    '..ADDDCA..',
    '.ADCCCCBA.',
    '.ACCBCBBA.',
    'ACCCBBBBAA',
    'ABBBBBBAAA',
    '.AAAAAAAA.',
  ]);
  g.restore();
}
function cliff() {
  for (let x = 6; x < 240; x++) {
    let k = coast(x, 73),
      w = S(x * 0.15) * 3 + S(x * 0.35) * 1.6 + 0.7 * C(x * 0.92),
      j = ri(3);
    if (k < 8) continue;
    let y = F(70 + w + 3 * C(x * 0.06)),
      h = F(15 + 3 * S(x * 0.11) + 1.6 * C(x * 0.33));
    let c = ['#76473f', '#a95941', '#bf6942', '#e89754', '#ebac68', '#ba6842', '#944e3d'][
      F((x + ri(2)) / 2) % 7
    ];
    p(x, y, 1, h + 3, '#4d5641');
    p(x, y + 1, 1, h, c);
    p(x, y + 2, 1, j + 2, '#914935');
    p(x, y + 1, 1, 2 + j, '#594539');
    for (let z = y; z > 18; z--) {
      if (coast(x, z + 9) < 3) break;
      p(x, z, 1, 1, z == y ? '#2c7651' : z > y - 3 ? '#529643' : pick(['#85be4a', '#90c952', '#90c952']));
    }
    if (rnd() < 0.16) p(x, y + h, 1, 2, '#68a947');
  }
  for (let y = 51; y < 100; y++) {
    let x = F(river(y)),
      u = R(river(68));
    if (y < 70) x = u + R(3 * S(y * 0.15));
    if (y >= 65 && y < 91) x = u;
    let r = y < 66 ? 5 : y < 90 ? 7 : y < 96 ? 10 : 9;
    if (y < 65) {
      p(x - r - 1, y, 2 * r + 3, 1, '#3f896c');
      p(x - r, y, 2 * r + 1, 1, '#44c6cb');
      continue;
    }
    if (y < 92) {
      p(x - r - 2, y, 2 * r + 5, 1, '#365565');
      p(x - r, y, 2 * r + 1, 1, '#56ced9');
      p(x - r + 1, y, 2, 1, '#c2f9ec');
      p(x + 3, y, 2, 1, '#dafbee');
      p(x - 1, y, 2, 1, '#91eef0');
    } else if (y < 97) p(x - r, y, 2 * r + 1, 1, '#48cacb');
  }
}
function pine(x, y, s = 1) {
  shadow(x, y, 8 * s, 2 * s);
  p(x - 2, y - 8, 5, 9, b);
  p(x - 1, y - 6, 2, 7, wood);
  for (let i = 0; i < 3; i++) {
    let h = R((12 - i) * s),
      w = R((9 - i * 1.6) * s),
      v = y - R((5 + i * 6) * s);
    for (let a = 0; a <= h; a++) {
      let j = F((a * w) / h) + (a % 4 == 1 ? -1 : 0);
      let z = v - h + a;
      p(x - j - 1, z, 2 * j + 3, 2, dk);
      p(x - j, z, 2 * j + 1, 1, a > h - 2 ? '#19554c' : '#217257');
      if (a < h - 1) {
        p(x - j, z, j + 1, 1, a > h - 4 ? '#268459' : '#3c9959');
        if (j > 1) p(x - j, z, F(j * 0.55), 1, '#78bc52');
      }
    }
    for (let k = 0; k < 3; k++) p(x + ri(w) - ri(w), v - ri(5), 1 + ri(2), 1, '#46aa5f');
  }
  p(x, y - R(27 * s), 1, 2, '#c5db64');
}
function leaf(x, y, r, t = 0) {
  const colors =
    t === 1
      ? ['#414c3d', '#647d32', '#a7b936', '#cdd749', '#f6ed6a']
      : t === 2
        ? ['#125446', '#1e7951', '#42a557', '#79c546', '#b9db4e']
        : ['#1b5340', '#348043', '#62ac40', '#8dca3e', '#caea61'];
  let a = [];
  for (let j = 0; j < 9; j++) {
    let t = (j * TAU) / 9;
    a.push([R(x + C(t) * r * 0.58), R(y + S(t) * r * 0.54), R(r * (0.41 + rnd() * 0.15))]);
  }
  a.push([x, y, R(r * 0.76)]);
  for (let k = 0; k < 2; k++) for (let [u, v, z] of a) o(u, v, z - k, z - k, colors[k]);
  for (let [u, v, z] of a) {
    if (v > y + r * 0.31) continue;
    o(u, v - 1, z - 1, z - 1, colors[2]);
    o(u - 1, v - 2, z - 2, z - 2, colors[3]);
    p(u - 2, v - z + 1, 3, 1, colors[4]);
    p(u - 3, v - z + 2, 1, 1, colors[4]);
  }
  for (let j = 0; j < r * 2; j++) {
    let u = x + ri(r * 1.6) - F(r * 0.8),
      v = y + ri(r * 1.4) - F(r * 0.69);
    p(u, v, ri(3) + 1, 1, colors[v > y + 1 ? pick([1, 2, 3]) : pick([2, 3, 4])]);
  }
}
function tree(x, y, r = 10, kind = 0, apple = false) {
  if (!apple) shadow(x, y, r, 3);
  p(x - 2, y - r, 5, r + 1, b);
  p(x - 1, y - r, 3, r, wood);
  p(x - 1, y - 4, 1, 4, tan);
  p(x - 4, y, 8, 1, darkWood);
  l(x, y - 4, x - 5, y - 9, darkWood, 2);
  l(x, y - 3, x + 5, y - 9, b, 2);
  leaf(x, y - r - 4, r, kind);
  if (apple)
    for (let [u, v] of [
      [-4, -4],
      [3, -2],
      [0, 3],
      [-5, 2],
      [5, 3],
    ]) {
      p(x + u - 1, y - r - 4 + v, 3, 3, '#863546');
      p(x + u - 1, y - r - 4 + v, 2, 2, '#fc5434');
      p(x + u - 1, y - r - 4 + v, 1, 1, light);
    }
}
function fence(x, y, n) {
  p(x, y - 5, n * 7, 5, darkWood);
  p(x, y - 4, n * 7, 2, tan);
  p(x, y - 1, n * 7, 1, '#be8051');
  for (let k = 0; k <= n; k++) {
    let u = x + k * 7;
    p(u - 1, y - 7, 4, 9, b);
    p(u, y - 6, 2, 7, wood);
    p(u, y - 7, 2, 2, light);
    p(u, y - 4, 1, 4, tan);
  }
}
function farm(x, y, w, h) {
  pixelBox(x, y, w, h, '#78423a', 2);
  for (let j = 1; j < h; j += 5) {
    p(x + 1, y + j, w - 2, 4, '#b57342');
    p(x + 1, y + j, w - 2, 1, '#e49c4d');
    for (let i = 2; i < w - 1; i += 3) {
      let u = x + i,
        v = y + j + 2;
      p(u, v - 4, 1, 6, '#936036');
      p(u - 1, v - 3, 1, 3, '#ffad32');
      p(u + 1, v - 4, 1, 3, '#ffd660');
      p(u, v - 6, 1, 5, pick(['#ffe361', '#ffbb39', '#ffcb43']));
      p(u, v - 6, 1, 2, '#fff49e');
    }
  }
}
function post(x, y) {
  p(x - 2, y - 6, 5, 9, b);
  p(x - 1, y - 5, 3, 7, wood);
  p(x - 1, y - 5, 1, 6, tan);
  p(x - 2, y - 6, 4, 2, light);
}
function bridge() {
  for (let k = 0; k < 2; k++) p(84, 146 + k * 11, 59, 3, b);
  for (let k = 0; k < 12; k++) {
    let x = 84 + 5 * k,
      y = 144 - R(S((k * PI) / 11) * 2);
    p(x, y, 5, 14, b);
    p(x, y, 4, 13, k % 2 ? wood : '#c77d49');
    p(x, y, 1, 12, tan);
    p(x, y, 4, 2, light);
    p(x, y + 11, 4, 1, '#8d4d39');
    p(x + 2, y + ri(6) + 3, 1, 2, '#a35c35');
  }
  for (let x of [85, 104, 124, 142]) post(x, 144);
  p(85, 139, 58, 2, darkWood);
  p(85, 139, 58, 1, tan);
}
function dock() {
  p(67, 243, 21, 31, '#1b6682');
  for (let i = 0; i < 8; i++) {
    let y = 241 + i * 4;
    p(65, y, 23, 4, b);
    p(66, y, 21, 3, i % 2 ? '#bb7040' : '#d99050');
    p(66, y, 21, 1, tan);
    p(68 + ri(10), y + 2, ri(6) + 1, 1, darkWood);
  }
  for (let x of [66, 87]) for (let y of [246, 259, 271]) post(x, y);
}

function windowAt(x, y, w = 6, h = 7) {
  p(x - 1, y - 1, w + 2, h + 2, darkWood);
  p(x, y, w, h, b);
  p(x + 1, y + 1, w - 2, h - 2, '#4b8194');
  p(x + 1, y + 1, w - 2, 2, '#aacac1');
  p(x + F(w / 2), y, 1, h, b);
  p(x, y + F(h / 2), w, 1, b);
  p(x - 1, y + h, w + 2, 1, tan);
}
function roof(x, y, half, h) {
  for (let a = 0; a <= h; a++) {
    const w = R((half * a) / h),
      v = y + a;
    p(x - w - 1, v, 2 * w + 3, 2, b);
    p(x - w, v, 2 * w + 1, 1, a % 4 == 0 ? '#ab3b31' : '#e25637');
    p(x + 1, v, w, 1, a % 4 == 0 ? '#863041' : '#b83a34');
    if (a % 4 == 1) {
      p(x - w, v, w + 1, 1, '#ff8651');
      p(x + 1, v, w, 1, '#d34b3b');
    }
    for (let t = -w + 2; t < w; t += 5) p(x + t, v, 1, 1, t > 0 ? '#a33732' : '#ce462f');
    p(x - w, v, 2, 1, '#ffad55');
    p(x + w - 1, v, 1, 1, '#da6243');
  }
  p(x - half - 1, y + h + 1, 2 * half + 3, 2, b);
  p(x - half, y + h + 1, 2 * half + 1, 1, '#803039');
  p(x - 2, y - 1, 5, 2, b);
  p(x - 1, y - 1, 3, 1, light);
}
function house(x, y, type = 0) {
  shadow(x, y, 21, 4);
  let w = type == 1 ? 16 : 14;
  p(x - w, y - 19, 2 * w + 1, 20, b);
  p(x - w + 1, y - 17, 2 * w - 1, 16, '#f6d399');
  p(x + 7, y - 17, w - 7, 16, '#d59363');
  p(x - w + 1, y - 16, 2 * w - 1, 4, '#c78558');
  p(x - w + 1, y - 2, 2 * w - 1, 2, '#875148');
  for (let u of [-w + 1, 6, w - 2]) {
    p(x + u, y - 16, 2, 15, darkWood);
    p(x + u, y - 12, 1, 11, wood);
  }
  let u = x - 7;
  p(u - 1, y - 11, 8, 12, b);
  p(u, y - 10, 6, 10, '#985438');
  p(u + 1, y - 10, 1, 10, tan);
  p(u + 4, y - 6, 1, 2, light);
  p(u - 1, y, 8, 1, wood);
  p(u - 2, y + 1, 10, 1, '#fac283');
  windowAt(x + 1, y - 11, 5, 6);
  windowAt(x + 9, y - 11, 5, 6);
  for (let j = 0; j < 2; j++) {
    let u = x + (j ? 11 : -11);
    p(u - 3, y - 2, 6, 3, sh);
    p(u - 3, y - 3, 5, 2, '#80ae39');
    p(u - 2, y - 4, 2, 2, '#ff6751');
    p(u + 1, y - 3, 2, 2, cream);
  }
  let cx = x + (type === 1 ? 10 : -11);
  p(cx - 2, y - 32, 6, 15, b);
  p(cx - 1, y - 31, 4, 13, '#d38359');
  p(cx, y - 29, 2, 2, light);
  p(cx - 3, y - 33, 8, 4, b);
  p(cx - 2, y - 32, 6, 2, '#eb9a67');
  for (let i = 0; i < 14; i++) {
    let v = y - 28 + i,
      wide = w - 4 + R(i * 0.64);
    p(x - wide - 1, v, 2 * wide + 3, 2, b);
    p(x - wide, v, 2 * wide + 1, 1, ['#ff8951', '#ef5c3b', '#e64831', '#b73a32'][i % 4]);
    p(x + 5, v, wide - 4, 1, ['#e9613b', '#cd4433', '#bf3833', '#9b3042'][i % 4]);
    for (let a = -wide + 2; a < wide; a += 5) {
      p(x + a, v, 1, 1, a > 5 ? '#a53338' : '#c94433');
      if (i % 4 === 0) p(x + a + 1, v, 2, 1, '#ff9955');
    }
    p(x - wide, v, 1, 1, '#ffc362');
  }
  p(x - w + 3, y - 29, w * 2 - 5, 2, b);
  p(x - w + 4, y - 29, w * 2 - 8, 1, '#ffab64');
  p(x - w - 5, y - 15, w * 2 + 11, 2, b);
  p(x - w - 4, y - 15, w * 2 + 9, 1, '#7d3935');
  roof(x - 4, y - 32, 12, 15);
  for (let i = 0; i <= 12; i++) {
    let w = R(i * 0.74);
    p(x - 4 - w, y - 27 + i, 2 * w + 1, 1, darkWood);
    if (w > 1) p(x - 3 - w, y - 27 + i, 2 * w - 1, 1, '#ffe2a1');
  }
  p(x - 5, y - 24, 2, 10, wood);
  p(x - 12, y - 15, 16, 2, wood);
  windowAt(x - 6, y - 22, 5, 6);
  l(x - 15, y - 15, x - 4, y - 30, b, 2);
  l(x - 4, y - 30, x + 7, y - 15, b, 2);
  l(x - 15, y - 16, x - 4, y - 31, '#ff9d55');
  l(x - 4, y - 31, x + 7, y - 16, '#ee6343');
}
const mx = 63,
  my = 116;
function mill(x, y) {
  shadow(x, y, 21, 4);
  for (let a = 0; a <= 34; a++) {
    let w = 10 + F(a / 6),
      v = y - 34 + a;
    p(x - w - 1, v, w * 2 + 3, 1, b);
    p(x - w, v, w * 2 + 1, 1, '#ffdda3');
    p(x - w + 1, v, 6, 1, '#fff2be');
    p(x + 5, v, w - 4, 1, '#e09867');
    p(x + w - 4, v, 5, 1, '#bf7653');
    if (a % 5 === 0) p(x - w + ri(w), v, 3, 1, '#edbd83');
  }
  for (let a = 0; a < 2; a++) {
    let v = y - 1 - a * 16,
      w = 16 - 2 * a;
    p(x - w, v - 2, 2 * w + 1, 4, b);
    p(x - w + 1, v - 1, 2 * w - 1, 2, darkWood);
    p(x - w + 1, v - 2, 2 * w - 1, 1, tan);
  }
  p(x - 4, y - 10, 9, 12, b);
  p(x - 3, y - 11, 7, 1, b);
  p(x - 3, y - 9, 7, 10, wood);
  p(x - 2, y - 9, 1, 10, tan);
  p(x, y - 9, 1, 10, darkWood);
  p(x + 2, y - 4, 1, 1, light);
  windowAt(x - 12, y - 12, 5, 7);
  windowAt(x + 8, y - 12, 5, 7);
  roof(x, y - 52, 15, 18);
  p(x - 1, y - 60, 2, 11, b);
  p(x + 1, y - 59, 10, 5, b);
  p(x + 1, y - 58, 9, 3, '#ed4d32');
  p(x + 1, y - 58, 5, 1, '#ffad5c');
  p(x - 1, y - 61, 3, 3, light);
}
const woods = [
  [16, 74, 0.84],
  [27, 69, 1.07],
  [39, 66, 0.83],
  [48, 65, 1.12],
  [63, 62, 0.74],
  [80, 61, 0.91],
  [94, 59, 1.1],
  [107, 60, 0.81],
  [139, 61, 0.85],
  [151, 64, 1.04],
  [167, 61, 0.88],
  [177, 66, 1.07],
  [196, 65, 0.96],
  [209, 67, 1.12],
  [223, 71, 0.89],
  [231, 83, 0.9],
  [2, 98, 1],
  [13, 104, 1.14],
  [21, 113, 0.84],
  [95, 105, 0.95],
  [202, 93, 1.06],
  [221, 99, 1.02],
  [230, 110, 1.1],
  [11, 193, 1.1],
  [215, 188, 1.06],
  [229, 197, 1.2],
  [204, 200, 0.83],
  [4, 210, 1.15],
  [17, 223, 1.2],
  [29, 228, 0.83],
  [100, 228, 1.02],
  [109, 239, 0.78],
  [195, 228, 0.88],
  [211, 221, 1.08],
  [231, 212, 1.1],
];
const treeSpots = [
  [24, 110, 10],
  [8, 134, 9],
  [30, 89, 9],
  [12, 88, 7],
  [101, 75, 8],
  [149, 93, 11],
  [215, 111, 11],
  [203, 125, 8],
  [237, 132, 11],
  [16, 178, 10],
  [5, 181, 8],
  [89, 211, 9],
  [37, 221, 10],
  [45, 233, 7],
  [144, 215, 10],
  [166, 231, 10],
  [178, 227, 8],
  [12, 236, 10],
  [223, 236, 11],
  [233, 165, 9],
  [153, 124, 7],
];
function landscape(stage) {
  map();
  cliff();
  dock();
  bridge();
  for (let [x, y] of [
    [11, 69],
    [5, 76],
    [229, 59],
    [90, 87],
    [100, 89],
    [111, 92],
    [137, 92],
    [154, 63],
    [14, 236],
    [25, 242],
    [37, 249],
    [111, 252],
    [105, 255],
    [119, 261],
    [189, 238],
    [196, 244],
    [232, 229],
    [218, 237],
  ])
    rock(x, y);
  for (let [x, y, s] of woods) if (y < 76) pine(x, y, s);
  for (let [x, y, r] of [
    [50, 73, 5],
    [76, 71, 7],
    [89, 69, 6],
    [194, 71, 5],
    [161, 71, 6],
    [135, 68, 6],
    [222, 73, 5],
  ])
    leaf(x, y, r, 2);
  farm(14, 127, 39, 23);
  farm(181, 130, 35, 18);
  farm(34, 204, 26, 13);
  fence(15, 123, 5);
  fence(181, 125, 5);
  fence(163, 172, 5);
  fence(222, 152, 2);
  fence(12, 151, 3);
  fence(47, 151, 2);
  fence(176, 204, 3);
  fence(79, 235, 3);
  let draw = [];
  for (let [x, y, s] of woods) if (y >= 76) draw.push([y, () => pine(x, y, s)]);
  for (let [x, y, s] of [
    [117, 53, 0.84],
    [125, 51, 0.9],
    [129, 60, 0.66],
  ])
    pine(x, y, s);
  for (let [x, y, r] of treeSpots) draw.push([y, () => tree(x, y, r, pick([0, 0, 2]))]);
  for (let [x, y] of [
    [7, 151],
    [85, 127],
    [97, 217],
    [224, 176],
    [22, 203],
    [62, 238],
    [161, 226],
    [227, 127],
    [104, 165],
  ])
    draw.push([y, () => rock(x, y)]);
  draw.sort((a, b) => a[0] - b[0]).forEach((a) => a[1]());
  eraSettlement(stage);
}
function shrine() {
  const x = 141,
    y = 136;
  o(x, y, 10, 3, '#3e8149');
  p(x - 9, y - 3, 19, 5, '#414254');
  p(x - 8, y - 3, 17, 3, '#b0a498');
  p(x - 7, y - 4, 15, 2, '#fff0c4');
  p(x - 5, y - 11, 11, 7, '#444258');
  p(x - 4, y - 10, 9, 6, '#967784');
  p(x - 3, y - 10, 2, 6, '#eec69a');
  p(x - 6, y - 12, 13, 4, '#533e52');
  p(x - 5, y - 12, 11, 2, '#ffcb7b');
  p(x - 6, y - 12, 11, 1, cream);
  for (let j of [-8, 8]) {
    p(x + j - 1, y - 8, 3, 5, '#663e4b');
    p(x + j, y - 8, 1, 4, cream);
    p(x + j - 1, y - 10, 3, 3, '#ed6726');
    p(x + j, y - 11 - (j > 0), 1, 4, '#fff474');
  }
}
function eraSettlement(stage) {
  const goldLight = '#ffd45c',
    snow = '#fff7dc',
    slate = '#353955',
    iceBlue = '#e2fff8',
    pool = '#62edf1';
  const lots = [
    [63, 116],
    [176, 117],
    [48, 193],
    [180, 198],
  ];
  function slab(x, y, w, h, face, dim, shine = snow, line = slate) {
    p(x, y, w, h, line);
    p(x + 1, y + 1, w - 2, h - 2, face);
    p(x + w - 1 - F(w * 0.23), y + 1, F(w * 0.23), h - 2, dim);
    p(x + 1, y + 1, w - 2, 1, shine);
  }
  function portal(x, y, w = 4, h = 11) {
    pixelBox(x - w - 1, y - h - 2, w * 2 + 3, h + 4, snow, 3);
    pixelBox(x - w, y - h - 1, w * 2 + 1, h + 3, b, 3);
    for (let i = -w + 1; i < w; i += 2) p(x + i, y - h + 2, 1, h - 2, darkWood);
    p(x - 1, y - 5, 2, 2, tan);
    p(x - w - 1, y + 1, w * 2 + 3, 1, tan);
  }
  function hideFields(dead) {
    for (const [x, y, w, h] of [
      [12, 116, 51, 37],
      [180, 118, 37, 32],
      [33, 201, 27, 18],
    ]) {
      pixelBox(x, y, w, h, dead ? '#937967' : '#86c554', 5);
      for (let i = 0; i < w * 2; i++) {
        const u = x + 2 + ((i * 13) % (w - 5)),
          v = y + 2 + ((i * 31) % (h - 4));
        p(
          u,
          v,
          1 + (i % 3),
          1,
          dead ? ['#715d57', '#bda07b', '#836960'][i % 3] : ['#6eac41', '#acdb65', '#95d458'][i % 3],
        );
      }
      if (!dead)
        for (let i = 0; i < 3; i++) {
          const a = x + 7 + F(w * i * 0.26),
            d = y + h - 5 - (i % 2) * 4;
          o(a, d, 6, 2, '#498645');
          leaf(a, d - 3, 5, i % 2 ? 2 : 0);
          for (let j of [-3, 0, 3]) {
            p(a + j, d - 4 + F(j / 2), 2, 2, '#a4383b');
            p(a + j, d - 4 + F(j / 2), 1, 1, '#ff8863');
          }
        }
    }
  }
  function tent(x, y, w) {
    shadow(x, y, w + 2, 3);
    const h = 2 * w;
    for (let d of [-1, 1]) {
      l(x + d * 4, y - h - 5, x - d * 3, y - h + 6, b, 2);
      l(x + d * 4, y - h - 5, x - d * 3, y - h + 6, tan);
    }
    for (let j = 0; j < h; j++) {
      const v = y - h + j,
        k = 1 + F(j * 0.48);
      p(x - k - 1, v, 2 * k + 3, 2, b);
      for (let u = -k; u <= k; u++) {
        let shade = u > k * 0.28 ? 2 : u < -0.22 * k ? 0 : 1;
        let c = ['#ffdf8b', '#e6a957', '#bc6b3d'][shade];
        if (j === 4 || j === 5 || j === h - 3 || j === h - 2) c = shade === 2 ? '#743e35' : '#994434';
        if (j > 6 && j < 12 && Math.abs(9 - j) + Math.abs(((u + 60) % 6) - 3) < 3)
          c = shade === 2 ? '#942c2e' : '#ed5831';
        if (j === 12 || j === 13) c = shade === 2 ? '#325359' : '#348583';
        if (j > 13 && (u * 4 + j) % 8 === 0) c = shade === 2 ? '#9c5434' : '#cc8441';
        p(x + u, v, 1, 1, c);
      }
      if (j > h - 12) {
        const a = F((j - h + 12) * 0.42);
        p(x - a - 1, v, a * 2 + 3, 1, cream);
        p(x - a, v, a * 2 + 1, 1, b);
      }
    }
    for (let d of [-1, 1]) l(x + d * 4, y - h + 6, x + d * (w + 2), y + 1, d > 0 ? darkWood : wood);
    p(x - 2, y - h, 5, 2, cream);
  }
  function stone(x, y, w, h) {
    slab(x, y, w, h, '#eadbc7', '#a5949c');
    p(x + 1, y + 2, 2, h - 3, '#fff4d5');
    for (let i = 4; i < h - 1; i += 4) {
      p(x + 1, y + i, w - 2, 1, '#997b7658');
      for (let u = 3 + (i % 8); u < w - 2; u += 7) p(x + u, y + i - 3, 1, 3, '#8366785b');
    }
    slab(x - 1, y + h - 4, w + 2, 5, '#b2a5a5', '#807482', '#e4d4b6');
  }
  function spire(x, y, h, w) {
    stone(x - w, y - h, w * 2 + 1, h);
    for (let i = 0; i < h - 12; i += 12) {
      p(x - 2, y - h + 6 + i, 4, 7, '#ac9393');
      p(x - 1, y - h + 5 + i, 2, 6, slate);
    }
    slab(x - w - 1, y - h, 2 * w + 3, 5, '#bdacaf', '#7a7793');
    for (let i = 0; i < 16; i++) {
      let a = F(1 + Math.pow(i / 15, 1.3) * (w + 1)),
        v = y - h - 15 + i;
      p(x - a - 1, v, 2 * a + 3, 2, slate);
      p(x - a, v, a + 1, 1, i % 4 === 3 ? '#335596' : '#5185c5');
      p(x + 1, v, a, 1, i % 4 === 3 ? '#2e366c' : '#3f5593');
      p(x - a, v, 1, 1, '#7ecfea');
    }
    p(x - 1, y - h - 17, 3, 4, slate);
    p(x, y - h - 17, 1, 3, goldLight);
  }
  function fortress(x, y, big) {
    shadow(x, y, big ? 28 : 22, 4);
    const span = big ? 20 : 14;
    if (big) {
      stone(x - 11, y - 42, 23, 36);
      roof(x, y - 56, 13, 14);
      windowAt(x - 6, y - 37, 5, 8);
      windowAt(x + 2, y - 37, 5, 8);
    }
    for (let d of [-1, 1]) spire(x + span * d, y, big ? 31 : 25, big ? 6 : 5);
    stone(x - span + 3, y - 23, 2 * span - 5, 24);
    for (let a = x - span + 3; a < x + span - 4; a += 5) slab(a, y - 27, 4, 6, '#e0cdbc', '#a8969b');
    p(x - span + 3, y - 22, 2 * span - 5, 2, '#877484');
    for (let d of [-1, 1]) {
      const u = x + (span - 6) * d;
      p(u - 2, y - 21, 5, 11, b);
      p(u - 1, y - 21, 3, 11, '#d63041');
      p(u, y - 14, 1, 5, goldLight);
      p(u - 1, y - 19, 3, 2, goldLight);
    }
    portal(x, y, 5, 13);
    o(x, y - 18, 3, 3, '#be7432');
    sparkle(x, y - 18, light, 2);
  }
  function factory(x, y, n, h, stacks) {
    const width = n * 11 + 3,
      a = x - F(width / 2);
    shadow(x, y, F(width / 2) + 3, 4);
    for (let i = 0; i < stacks; i++) {
      const u = a + 4 + i * 11,
        v = y - h - (i ? 22 : 30);
      slab(u, v, 8, y - v - 6, '#d56738', '#87393c', tan, b);
      for (let k = 3; k < y - h - v; k += 4) p(u + 1, v + k, 6, k === 7 ? 3 : 1, k === 7 ? cream : '#814239');
      p(u + 1, v + 3, 1, y - h - v - 2, '#f49059');
      slab(u - 1, v, 10, 5, '#585064', '#44374c', '#c2b29c');
    }
    slab(a, y - h, width, h + 1, '#d57048', '#ac483b', light, b);
    for (let j = 3; j < h; j += 3) {
      p(a + 1, y - h + j, width - 2, 1, '#923c374d');
      for (let i = 2 + (j % 6); i < width - 2; i += 6) p(a + i, y - h + j - 2, 1, 2, '#8a3d364e');
    }
    for (let i = 0; i < n; i++) {
      const u = a + i * 11 + 1;
      p(u, y - h + 1, 2, h - 2, '#ef9865');
      for (let j = 0; j < 11; j++) {
        let v = y - h - F(j * 0.64);
        p(u + j, v, 1, y - h - v + 3, slate);
        p(u + j, v, 1, 1, '#c9d6cf');
        if (j > 3 && j < 9) p(u + j, v + 2, 1, y - h - v - 1, '#7cc7cf');
      }
      windowAt(u + 3, y - h + 5, 6, 6);
      if (h > 22 && i !== 1) windowAt(u + 3, y - 9, 6, 6);
    }
    slab(a - 1, y - 3, width + 2, 4, '#6a5f6b', '#44364e', '#ad9380');
    portal(a + 17, y, 4, 8);
    p(a + 12, y - 11, 11, 2, '#624041');
    p(a + 12, y - 11, 11, 1, goldLight);
  }
  function city(x, y, w, h, style = 0) {
    let u = x - F(w / 2),
      v = y - h;
    const fill = ['#37769e', '#55619b', '#268890'][style],
      shade = ['#31486e', '#3e3a71', '#195271'][style];
    shadow(x, y, F(w / 2) + 2, 3);
    slab(u + 3, v - 4, w - 6, 7, fill, shade, iceBlue);
    slab(u - 1, v, w + 2, h + 1, fill, shade, iceBlue);
    p(u, v + 2, 2, h - 2, '#a3dede');
    p(u + w - 5, v + 2, 1, h - 2, '#83b6cc');
    for (let j = 0; j < h - 6; j += 5) {
      let d = v + 4 + j;
      p(u + 2, d - 1, w - 3, 4, shade);
      for (let a = 3; a < w - 2; a += 4) {
        let c =
          (a + j + x) % 9 < 3 ? '#ffe47a' : a > w - 6 ? '#3c76a5' : (a + j) % 3 === 0 ? iceBlue : '#54d3f0';
        p(u + a, d, 2, 2, c);
      }
      if (j % 15 === 0) p(u, d + 3, w, 1, '#91bbd1');
    }
    slab(u - 1, y - 6, w + 2, 7, shade, slate, '#ffad78');
    p(u + 3, y - 4, 5, 4, '#ffde72');
    p(u + 5, y - 4, 1, 4, slate);
  }
  function dome(x, y, r) {
    shadow(x, y, r + 3, 3);
    for (let [u, v, w, h, c] of [
      [x, y - 5, r + 1, r, slate],
      [x, y - 5, r, r - 1, '#335591'],
      [x - 1, y - 6, r - 1, r - 2, '#398bbc'],
      [x - 2, y - 8, r - 3, r - 5, '#56e0e8'],
    ]) {
      for (let i = 0; i <= h; i++) {
        let half = R(w * Math.sqrt(1 - (i / (h + 0.25)) ** 2));
        p(u - half, v - i, 2 * half + 1, 1, c);
      }
    }
    for (let d of [-1, 1]) {
      for (let j = 0; j < r; j++) {
        let i = F(Math.sqrt(r * r - j * j) * 0.48);
        p(x + d * i, y - 5 - j, 2, 1, '#bafbf5');
      }
    }
    p(x - 5, y - 3 - r, 5, 2, iceBlue);
    p(x - 8, y - r, 3, 2, iceBlue);
    slab(x - r - 2, y - 9, 2 * r + 5, 11, '#dbebe8', '#88aece', iceBlue);
    p(x - r, y - 6, 2 * r + 1, 4, '#37558d');
    for (let i = -r + 1; i < r - 1; i += 4) p(x + i, y - 5, 3, 1, pool);
    slab(x - 4, y - 8, 9, 10, '#707eae', '#555884');
    p(x - 2, y - 5, 5, 6, slate);
    p(x - 1, y - 4, 3, 4, pool);
  }
  function spaceport(x, y) {
    shadow(x, y, 24, 4);
    slab(x - 23, y - 8, 47, 10, '#b4cde3', '#6278a5', iceBlue);
    p(x - 21, y - 5, 43, 4, slate);
    for (let i = -19; i < 21; i += 6) p(x + i, y - 4, 4, 2, pool);
    slab(x - 21, y - 46, 8, 38, '#748bb5', '#42527a');
    for (let i = 0; i < 5; i++) {
      l(x - 20, y - 45 + i * 7, x - 15, y - 40 + i * 7, iceBlue);
      p(x - 20, y - 39 + i * 7, 5, 1, slate);
    }
    slab(x - 22, y - 41, 18, 4, '#8ca6c2', '#636591');
    slab(x - 23, y - 48, 12, 7, '#dbe3eb', '#758bae');
    p(x - 21, y - 46, 8, 3, '#2268a5');
    for (let i = 0; i < 47; i++) {
      const v = y - 55 + i,
        a = F(Math.min(8, 1 + i * 0.54));
      const w = i < 27 ? 0 : F((i - 27) * 0.45);
      if (w) {
        p(x - a - w, v, 2 * (a + w) + 1, 1, slate);
        if (i < 43) p(x - a - w + 1, v, 2 * (a + w) - 1, 1, i < 39 ? '#dd5345' : '#ec904d');
      }
      const red = i < 10 || (i > 33 && i < 38);
      p(x - a, v, 2 * a + 1, 1, slate);
      p(x - a + 1, v, a * 2 - 1, 1, red ? '#f8603f' : '#dce4ec');
      p(x + F(a * 0.4), v, F(a * 0.6), 1, red ? '#ab3d4c' : '#8798bd');
      if (a > 3) p(x - a + 2, v, 2, 1, red ? '#ffba73' : iceBlue);
    }
    o(x, y - 33, 6, 6, slate);
    o(x, y - 33, 5, 5, '#6acde9');
    o(x, y - 33, 4, 4, '#3660ac');
    p(x - 3, y - 36, 4, 2, iceBlue);
    slab(x - 6, y - 13, 13, 6, '#5f6a87', '#3a456f');
    p(x - 4, y - 11, 9, 2, '#74fff4');
  }
  const saved = seed;
  seed = 4123;
  if (stage < 0) {
    hideFields(true);
    for (let [x, y] of lots) {
      o(x, y - 4, 20, 8, '#765447');
      o(x, y - 5, 17, 6, '#4f3c43');
      for (let i = -2; i < 3; i++) {
        const h = [17, 8, 5, 11, 19][(i + 2 + x) % 5],
          u = x + i * 7;
        slab(u - 3, y - h, 7, h, '#83777a', '#625762', '#b9a18c', b);
        for (let k = 0; k < h - 2; k += 5) p(u - 2, y - 2 - k, 5, 1, b);
        p(u - 3, y - h, 3, 3, '#534247');
        rock(u, y + ri(4));
      }
      l(x - 17, y - 16, x + 1, y - 7, b, 3);
      l(x - 16, y - 16, x + 1, y - 7, '#8c5846');
    }
    p(0, 34, 240, 202, '#42263873');
  } else if (stage === 0) {
    hideFields(false);
    tent(47, 108, 13);
    tent(80, 106, 11);
    tent(174, 116, 14);
    tent(47, 193, 11);
    tent(180, 197, 12);
    o(63, 114, 11, 5, '#b5774a');
    o(63, 114, 8, 3, '#77453a');
    for (let i = 0; i < 11; i++)
      o(63 + R(9 * C(i * 0.57)), 114 + R(4 * S(i * 0.57)), 2, 1, i % 2 ? '#dcc6a3' : '#8c8073');
  } else if (stage === 1) {
    mill(mx, my);
    house(176, 117, 1);
    house(48, 193);
    house(180, 198, 1);
  } else if (stage === 2) {
    fortress(63, 116, true);
    fortress(176, 117, false);
    house(48, 193);
    house(180, 198, 1);
  } else if (stage === 3) {
    factory(63, 116, 4, 26, 2);
    factory(176, 117, 3, 23, 1);
    house(48, 193);
    factory(180, 198, 3, 18, 1);
  } else if (stage === 4) {
    city(47, 108, 16, 34, 2);
    city(65, 113, 21, 53);
    city(81, 116, 15, 26, 1);
    city(176, 111, 20, 39, 1);
    city(162, 117, 14, 23);
    city(193, 117, 13, 30, 2);
    city(39, 189, 15, 24);
    city(55, 193, 16, 30, 2);
    city(171, 193, 14, 27);
    city(186, 198, 18, 22, 1);
    p(64, 49, 2, 8, slate);
    p(64, 49, 1, 7, iceBlue);
  } else {
    spaceport(63, 116);
    dome(177, 117, 18);
    dome(47, 193, 14);
    dome(180, 198, 16);
    for (let [x, y] of [
      [194, 94],
      [32, 173],
      [164, 176],
    ]) {
      p(x - 1, y, 3, 13, slate);
      p(x, y, 1, 12, iceBlue);
      o(x, y, 7, 3, slate);
      o(x, y - 1, 6, 2, pool);
      p(x - 3, y - 2, 6, 1, iceBlue);
    }
  }
  seed = saved;
}
