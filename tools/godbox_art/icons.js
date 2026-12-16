// GODBOX divine powers.
'use strict';
function gbFxStar(x, y) {
  pts(x - 7, y - 7, { d: '#b35835', a: '#ffb43b', y: '#ffe461', w: '#fffbd0' }, [
    '.......d.......',
    '......dwd......',
    '.....dwwyd.....',
    '.....dwyyd.....',
    'dddddwyyyyddddd',
    'dwwwwyyyyyyyayd',
    '.dwyyyyyyyaaad.',
    '..dyyyyyyyaad..',
    '...dyyyyyaad...',
    '...dyyaaaaad...',
    '..dyyyaaaaaad..',
    '..dyyadddaaad..',
    '..dyaad.daaad..',
    '.daadd...ddaad.',
    '.ddd.......ddd.',
  ]);
}
function gbFxFlake(x, y, r) {
  for (let j = 0; j < 6; j++) {
    const a = (j * PI) / 3 - PI / 2,
      h = r * 0.57,
      u = x + C(a) * h,
      v = y + S(a) * h;
    l(x, y, x + C(a) * r, y + S(a) * r, '#69c6ff', 2);
    if (r > 5) for (let e of [-0.9, 0.9]) l(u, v, u + C(a + e) * 4, v + S(a + e) * 4, '#abedff', 2);
    l(x, y, x + C(a) * r, y + S(a) * r, '#f3ffff');
  }
  p(x - 2, y - 2, 5, 5, '#b6f7ff');
  p(x - 1, y - 1, 3, 3, '#f9ffff');
}
function gbFxSun(x, y, r, a) {
  for (let j = 0; j < 10; j++) {
    const z = (j * PI) / 5 + a;
    l(x + (r + 2) * C(z), y + (r + 2) * S(z), x + (r + 5) * C(z), y + (r + 5) * S(z), '#fc6e35', 2);
  }
  o(x, y, r, r, '#dc4134');
  o(x, y - 1, r - 1, r - 1, '#ff8732');
  o(x, y - 2, r - 2, r - 2, '#ffb338');
  o(x - 1, y - 2, r - 3, r - 3, '#ffe569');
  p(x - 3, y - r + 2, 4, 2, '#fffad7');
}
function gbFxCloud(x, y, k) {
  for (let [u, v, r] of [
    [-7, 0, 5],
    [-2, -3, 6],
    [4, -2, 5],
    [8, 0, 4],
  ]) {
    const a = x + u * k,
      b = y + v * k;
    o(a, b, r * k, r * k, '#3b325f');
    o(a, b - 2, r * k - 1, r * k - 1, '#7661a0');
    o(a - 1, b - 3, r * k - 2, r * k - 2, '#ac99cf');
  }
  o(x, y, 10 * k, 4 * k, '#655489');
  o(x + 1, y + k, 8 * k, 3 * k, '#453765');
}
function miracleIcon(kind, x, y) {
  g.save();
  g.translate(R(x), R(y));
  if (kind === 'harvest') {
    for (let j of [-1, 1, 0]) {
      const top = j ? -7 : -11;
      l(-3 * j, 11, j * 7, top, '#dc8c34', 2);
      for (let i = 0; i < 4; i++) {
        const v = top + 3 * i,
          u = R((7 - i * 1.2) * j);
        p(u - 1, v, 3, 3, '#ef9832');
        p(u - 1, v, 2, 2, '#fff7aa');
        for (let d of [-1, 1])
          if (i) {
            p(u + 2 * d - 1, v - 1, 3, 3, '#ffbc38');
            p(u + 2 * d - 1, v - 1, 2, 1, '#ffeb73');
          }
      }
    }
    p(-5, 4, 11, 4, '#b0402c');
    p(-5, 4, 11, 2, '#ff7842');
    p(-1, 4, 3, 3, '#ffe59a');
    sparkle(9, 3, '#fff3a7', 2);
    sparkle(-8, -10, '#fffde5', 1);
  } else if (kind === 'star') {
    for (let i = 0; i < 3; i++)
      l(-6 + i * 3, 3, 6 + i * 2, -11 + i * 3, ['#9e80ec', '#a7d8ff', '#f8ae63'][i], 2);
    gbFxStar(-3, 3);
    sparkle(-8, -6, '#fff6c3', 2);
    sparkle(8, 6, '#fffaac', 1);
  } else if (kind === 'thunder') {
    gbFxCloud(0, -3, 1);
    pts(-5, -5, { a: '#ef8b3b', w: '#fff5a6', y: '#ffcb45' }, [
      '.....wwwwwy',
      '....wwwwwy.',
      '....wwwwy..',
      '...wwwwy...',
      '..wwwwy....',
      '..wwwy.....',
      '.wwwwwwwwyy',
      'wwwwwwwyyya',
      'aaayywyyya.',
      '....wyyya..',
      '....wyya...',
      '...wyya....',
      '...wya.....',
      '..wya......',
      '.wya.......',
      'ya.........',
    ]);
  } else if (kind === 'frost') {
    gbFxFlake(0, 0, 11);
    sparkle(8, -9, '#edfcff', 1);
    sparkle(-8, 9, '#edfcff', 1);
  } else if (kind === 'drought') {
    gbFxSun(0, -1, 6, 0);
    p(-11, 5, 22, 4, '#ef8d45');
    p(-9, 9, 18, 2, '#ab5836');
    l(-3, 5, 2, 7, '#71332a');
    l(2, 7, -2, 10, '#71332a');
    p(3, 6, 4, 1, '#71332a');
  }
  g.restore();
}
const navy = '#162e3c',
  gold = '#ffcd69',
  ivory = '#fff6d4';
function sunIcon(x, y, isMoon = false) {
  if (isMoon) {
    o(x, y, 6, 6, '#faf1ac');
    o(x + 3, y - 2, 5, 5, navy);
    sparkle(x + 4, y + 1, ivory, 1);
  } else {
    for (let i = 0; i < 8; i++)
      p(x - 1 + R(C((i * PI) / 4) * 6.5), y - 1 + R(S((i * PI) / 4) * 6.5), 2, 2, gold);
    o(x, y, 4, 4, '#ff9e3f');
    o(x, y - 1, 3, 3, '#ffe364');
    p(x - 2, y - 3, 2, 1, ivory);
  }
}
function powerIcon(sel, x, y) {
  if (sel === 1) {
    o(x - 6, y, 6, 5, '#7ebeda');
    o(x + 6, y - 1, 6, 6, '#80beda');
    o(x - 1, y - 4, 7, 7, '#b0e6f1');
    p(x - 8, y, 17, 6, '#7ebeda');
    o(x - 7, y - 2, 4, 4, '#d2f5ff');
    o(x - 1, y - 5, 6, 6, ivory);
    o(x + 6, y - 2, 5, 5, '#c8f3ff');
    p(x - 7, y - 2, 14, 5, '#c8eff8');
    p(x - 5, y - 7, 3, 3, '#fcfffa');
    for (let i = 0; i < 3; i++) {
      let a = i === 1 ? 3 : 0;
      p(x - 6 + i * 7, y + 7 + a, 2, 3, '#68d7ff');
      p(x - 7 + i * 7, y + 9 + a, 1, 2, '#55b5f0');
    }
  } else if (sel === 2) {
    seed = 377;
    tree(x, y + 11, 9, 0, true);
  } else if (sel === 8) {
    o(x - 1, y + 1, 11, 11, light);
    o(x + 4, y - 3, 9, 9, navy);
    sparkle(x + 6, y, ivory, 3);
    sparkle(x + 1, y - 8, ivory, 1);
  } else if (sel === 0) {
    o(x, y - 6, 12, 4, '#e48a34');
    o(x, y - 6, 10, 3, gold);
    o(x, y - 6, 9, 2, navy);
    gbFxStar(x, y + 3);
    sparkle(x + 10, y + 3, ivory);
    sparkle(x - 9, y + 6, ivory);
  } else if (sel === 9) {
    g.save();
    g.translate(x - 13, y - 9);
    g.scale(2, 2);
    pts(0, 0, { b: '#663944', c: '#bb6335', w: ivory, a: gold, y: '#deaa61', s: '#b54945' }, [
      '.bbb.....bbb.',
      'bwwwbbbbbwwwb',
      'bwwwwyaywwwwb',
      'bwywwyaywwywb',
      'bwwwyyaywwwwb',
      'bwywwyayyywwb',
      'bwwwyyaywwwwb',
      'baaacysycaaab',
      'bcccbbssbcccb',
      '.bbb.bss.bbb.',
    ]);
    g.restore();
    sparkle(x, y - 10, ivory, 3);
  } else if (sel === 10) {
    o(x, y, 11, 11, '#973048');
    o(x, y, 9, 9, '#dd4238');
    for (let j of [-1, 1]) l(x - 6 * j, y - 6, x + 6 * j, y + 6, '#ffe797', 3);
  } else if (sel === 11) {
    g.save();
    g.translate(x - 1, y - 1);
    g.scale(2, 2);
    lifeMark(0, 0);
    g.restore();
  } else if (sel === 12) {
    for (let j = 0; j < 4; j++)
      l(x - 7 + j * 3, y + 5, x + 3 + j * 3, y - 12 + j * 3, j % 2 ? gold : '#f33f34', 2);
    o(x - 3, y + 3, 9, 9, '#d63236');
    o(x - 3, y + 3, 7, 7, '#fc7322');
    o(x - 3, y + 3, 5, 5, '#632d48');
    o(x - 4, y + 2, 3, 3, '#b76a4b');
    p(x - 3, y + 2, 2, 2, '#773646');
    sparkle(x - 10, y - 6, ivory, 2);
  } else if (sel >= 3 && sel <= 7)
    miracleIcon(['harvest', 'star', 'thunder', 'frost', 'drought'][sel - 3], x, y);
  else {
    g.save();
    g.translate(x, y);
    g.scale(1.6, 1.6);
    sunIcon(0, 0, false);
    g.restore();
  }
}
