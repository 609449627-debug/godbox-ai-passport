// GODBOX people, family portraits and sheep. One character per source pixel.
'use strict';
function gbPixels(ctx, x, y, rows, ink) {
  rows.forEach((row, j) => {
    for (let i = 0, end; i < row.length; i = end) {
      end = i + 1;
      while (row[end] === row[i]) end++;
      if (row[i] === '.') continue;
      ctx.fillStyle = ink[row[i]];
      ctx.fillRect(x + i, y + j, end - i, 1);
    }
  });
}

function drawWalker(ctx, x, y, id, phase, dir, working) {
  const n = Math.abs(id | 0),
    beat = Math.sin(phase);
  const [light, cloth, fold] = [
    ['#ffad6a', '#dc5843', '#903648'],
    ['#96eed0', '#2da59e', '#235872'],
    ['#fff4a4', '#f2b139', '#b96834'],
    ['#9adffe', '#488ad6', '#414577'],
    ['#fffde0', '#ffedc3', '#bc927f'],
  ][n % 5];
  const [hair, lock] = [
    ['#743e37', '#bf6736'],
    ['#48304a', '#885053'],
    ['#bf652e', '#ffbf58'],
    ['#613b38', '#9c5541'],
  ][n % 4];
  const tan = n % 3 === 1;
  const c = {
    '#': '#372238',
    h: hair,
    l: lock,
    s: tan ? '#eea16b' : '#ffda9d',
    r: tan ? '#bf694c' : '#ed9465',
    a: light,
    b: cloth,
    d: fold,
    y: '#ffcf59',
    t: '#c77934',
    w: '#fff1ab',
    f: '#77423d',
    m: '#c8cfcd',
  };
  const step = working ? 0 : beat > 0.52 ? 1 : beat < -0.52 ? -1 : 0;
  const dip = working ? +(beat > 0.25) : +!step;
  ctx.save();
  ctx.translate(Math.round(x), Math.round(y));
  ctx.fillStyle = 'rgba(43,42,46,.29)';
  ctx.fillRect(-4, 0, 9, 1);
  ctx.fillRect(-3, -1, 7, 1);
  if (dir < 0) {
    ctx.scale(-1, 1);
    ctx.translate(-1, 0);
  }
  gbPixels(
    ctx,
    -3,
    -2,
    step === 1
      ? ['.#####.', '#f..#f#', '....##.']
      : step === -1
        ? ['.#####.', '#f#.##.', '###....']
        : ['.#####.', '.#f#f#.', '.##.##.'],
    c,
  );
  ctx.translate(working ? dip : 0, dip - 1);
  const hat = n % 3 === 0;
  gbPixels(
    ctx,
    -5,
    -12,
    hat
      ? ['...#####...', '..#ywwyy#..', '..#ttttt#..', '#wyyyyyyyt#', '.dhhrrrrrd.']
      : ['....####...', '..##hllh#..', '.#hllhhhh#.', '.#hhhhshh#.', '.#hhsssss#.'],
    c,
  );
  gbPixels(
    ctx,
    -5,
    -7,
    ['.#hr#ss#s#.', '..#hrsssr#.', '...##rr##..', '..#abadb#..', '..#sdbbb#..', '...#ddd#...'],
    c,
  );
  if (working) {
    const angle = Math.floor((beat + 1) * 1.5);
    for (let i = 0; i < 5; i++) {
      const ox = 2 + i,
        oy = -3 + Math.round(((angle - 2) * i) / 2);
      ctx.fillStyle = c['#'];
      ctx.fillRect(ox, oy, 1, 2);
      ctx.fillStyle = c.t;
      ctx.fillRect(ox, oy, 1, 1);
    }
    gbPixels(ctx, 5, -8 + angle * 2, ['###', '#m#', '.#.'], c);
    gbPixels(ctx, 1, -4, ['.##', 'bs#', '.##'], c);
  } else {
    gbPixels(ctx, -3 + step, -4, ['#a#', '#s#', '.##'], c);
    if (step < 1) gbPixels(ctx, 2, -4, ['b#', 's#', '##'], c);
  }
  ctx.restore();
}

function drawSheep(ctx, x, y, phase, dir) {
  const t = Math.sin(phase),
    stride = Math.abs(t) > 0.58;
  const c = { '#': '#39293c', w: '#fff9dc', s: '#d8c8b3', d: '#9a7a75', b: '#694752', r: '#f4967e' };
  ctx.save();
  ctx.translate(Math.round(x), Math.round(y));
  ctx.fillStyle = 'rgba(43,42,46,.25)';
  ctx.fillRect(-5, 0, 11, 1);
  if (dir < 0) {
    ctx.scale(-1, 1);
    ctx.translate(-1, 0);
  }
  gbPixels(ctx, -5, -1, stride ? ['.#b..#b#.', '#b#...##.'] : ['.##..##..', '.#b..#b..'], c);
  gbPixels(
    ctx,
    -6,
    -8 + +!stride,
    [
      '...###.###...',
      '..#www#www#..',
      '##wwwwwwsww#.',
      '#wwwwws#r#ss#',
      '.#swwws#bww#.',
      '.#sswsss###..',
      '..######.....',
    ],
    c,
  );
  gbPixels(
    ctx,
    0,
    -8 + +(t < -0.32),
    ['..###..', '.#www#.', '#sswws#', '#rbbsb#', '.#bb#b#', '..#bbd#', '...###.'],
    c,
  );
  ctx.restore();
}
function lifeInk(n, age, dead) {
  const [a, b, d] = [
    ['#ffac73', '#dd5746', '#943445'],
    ['#92edce', '#299d98', '#215477'],
    ['#fff3a0', '#f3ad32', '#b66631'],
    ['#96dbff', '#4385cf', '#403f7a'],
    ['#ffffe8', '#ffe6bb', '#b98870'],
  ][n % 5];
  const [h, l] =
    age >= 60
      ? ['#ada3a7', '#ffefdc']
      : [
          ['#743e37', '#c96c3a'],
          ['#48304a', '#925463'],
          ['#b36233', '#ffc653'],
          ['#613b38', '#ae6241'],
        ][n % 4];
  const tan = n % 3 === 1;
  const ink = {
    '#': '#352537',
    a,
    b,
    d,
    h,
    l,
    s: tan ? '#f0b27e' : '#ffdbab',
    r: tan ? '#c26c4b' : '#ec9464',
    p: '#ff836d',
    c: '#af4d4a',
    w: '#fffbe0',
    y: '#ffcf55',
    v: '#b0643e',
  };
  if (dead)
    Object.assign(ink, {
      a: '#d3c7ba',
      b: '#998b85',
      d: '#685864',
      h: '#716071',
      l: '#a3918e',
      s: '#f0e1cb',
      r: '#b49586',
      p: '#cca795',
      c: '#8e746c',
      y: '#c7b29c',
      v: '#8f7064',
    });
  return ink;
}
function lifePortrait(person, x, y) {
  const { age, id, dead } = person,
    ill = !dead && person.sick > 0,
    old = age >= 60,
    baby = age < 3,
    kid = age < 18;
  const c = lifeInk(id, age, dead),
    blink = dead || ill;
  g.save();
  g.translate(R(x) + 1, R(y));
  g.scale(2, 2);
  const top = baby
    ? [
        '......#####......',
        '....##aawaa##....',
        '...#awwwwwwaa#...',
        '..#awwbawwwwaa#..',
        '..#wwa#####awa#..',
        '..#wa#rsssr#aw#..',
        '..#w#sshhssr#w#..',
      ]
    : id % 3 === 0 && !old
      ? [
          '......#####......',
          '....##ywwyy##....',
          '...#ywwyyyyyy#...',
          '...#vvvvvvvvv#...',
          '..#ccccwwwcccc#..',
          '##wwyyyyyyyyyyy##',
          '####hrrrrrrrh####',
        ]
      : id % 2
        ? [
            '.......##........',
            '....###ll####....',
            '...#hllhhhlhh#...',
            '..#hlllhhhlhlh#..',
            '..#lhhhhlhhhhh#..',
            '..#hhhlhhhrhhh#..',
            '..#hhhrrhrsrhh#..',
          ]
        : [
            '.....####.##.....',
            '....#llhh#lh#....',
            '...#hllhlhhhh#...',
            '..#hhhlhhhhlhh#..',
            '..#hlhhhhlhhhl#..',
            '..#hhhrhhhrhlh#..',
            '..#hhrsrhrsrhh#..',
          ];
  pts(
    0,
    13,
    c,
    baby
      ? [
          '...#awrrrrrwa#...',
          '..#awwwaawwbaa#..',
          '..#baawaabbwwb#..',
          '..#bbaaawwawbb#..',
          '...#bbwwaaabb#...',
        ]
      : kid
        ? [
            '.....##rrr##.....',
            '.....#arrrb#.....',
            '...##aabwbba##...',
            '..#aabbbdbbbaa#..',
            '..#abddbybbddb#..',
          ]
        : [
            '.....##rrr##.....',
            '...##awrcrwa##...',
            '..#aabawywabaa#..',
            '.#aabbabdbabbba#.',
            '.#bbddbbybbddbb#.',
          ],
  );
  g.save();
  g.translate(0, kid ? 1 : 0);
  pts(0, 0, c, top);
  pts(0, 7, c, [
    baby ? '..#w#rsssssr#w#..' : '.#hhrsssssssrhh#.',
    baby ? '..#wrsssssssrw#..' : '#srsssssssssssrs#',
    baby ? '..#wrsssssssrw#..' : '#srsssssssssssrs#',
    baby ? '..#arpprsrppra#..' : '.##rpprsssrppr##.',
    '...#rsssssssr#...',
    '....#rsssssr#....',
    '.....##rrr##.....',
  ]);
  for (let u of [5, 10]) {
    p(u, 9, 2, 1, c['#']);
    if (!blink) {
      p(u, 8, 2, 1, c['#']);
      p(u, 8, 1, 1, c.w);
    }
    if (old) {
      p(u - 1, 7, 3, 1, c.l);
      p(u - 1, 10, 1, 1, c.c);
    }
  }
  if (baby) {
    p(7, 10, 3, 2, c.d);
    p(7, 10, 3, 1, c.w);
    p(8, 11, 1, 1, c.a);
  } else if (ill) {
    p(7, 11, 3, 1, c.c);
    p(8, 10, 1, 1, c.c);
  } else {
    p(8, 11, 1, 1, c.c);
    if (!dead) {
      p(7, 10, 1, 1, c.c);
      p(9, 10, 1, 1, c.c);
    }
  }
  if (old) {
    for (let i of [4, 9]) {
      p(i, 7, 4, 1, c.d);
      p(i, 10, 4, 1, c.d);
      p(i, 8, 1, 2, c.d);
      p(i + 3, 8, 1, 2, c.d);
    }
    p(8, 8, 1, 1, c.d);
  }
  if (kid && !baby) {
    p(12, 5, 3, 1, c.y);
    p(13, 4, 1, 3, c.w);
  }
  if (ill) {
    p(4, 6, 9, 1, '#f5fffc');
    p(5, 7, 7, 1, '#a6d7dd');
  }
  g.restore();
  g.restore();
  if (dead) sparkle(x + 29, y + 28, '#fff9d3', 4), sparkle(x + 29, y + 28, '#f4ab36', 2);
  else if (ill) lifeMark(R(x) + 30, R(y) + 6);
}
function lifeMark(x, y) {
  pts(x - 4, y - 4, { w: '#f8fffb', r: '#dc413a', d: '#6d3742' }, [
    '..ddddd..',
    '..dwwwd..',
    'dddwrwddd',
    'dwwrrrwwd',
    'dwrrrrrwd',
    'dwwrrrwwd',
    'dddwrwddd',
    '..dwwwd..',
    '..ddddd..',
  ]);
}
function lifeWalker(person, x, y, phase, dir, working) {
  const { age, id, dead } = person,
    ill = person.sick > 0;
  x = R(x);
  y = R(y);
  if (dead) {
    pts(x - 3, y - 6, { a: '#847e87', b: '#c5bbb0', c: '#454358' }, [
      '..ccc..',
      '.cbbbc.',
      '.cbabc.',
      '.cbbbc.',
      '.cbbbc.',
      'cbbbbbc',
      'caaaaac',
    ]);
    return;
  }
  if (age >= 18) {
    drawWalker(g, x, y, id, phase, dir, working);
    if (age >= 60) {
      const dip = working ? +(S(phase) > 0.25) : +(Math.abs(S(phase)) <= 0.52);
      g.save();
      g.translate(x + (working ? dir * dip : 0), y + dip - 13);
      g.scale(dir, 1);
      pts(-5, 0, lifeInk(id, age), [
        '...#####...',
        '..#wlllh#..',
        '.#wlllhhh#.',
        '#llhhlshhh#',
        '.#lhsssssh#',
      ]);
      if (!working) {
        p(4, 9, 3, 1, '#513136');
        p(6, 10, 1, 4, '#513136');
      }
      g.restore();
    }
  } else {
    const baby = age < 3,
      stride = Math.abs(S(phase)) > 0.5;
    g.save();
    g.translate(x, y);
    g.scale(dir, 1);
    p(-3, 0, 7, 1, '#35253766');
    if (baby)
      pts(-3, -7 - +stride, lifeInk(id, age), [
        '..###..',
        '.#awa#.',
        '#asssa#',
        '#s#s#s#',
        '#wrcrw#',
        '#abawb#',
        '.#bwa#.',
        '..###..',
      ]);
    else
      pts(-4, -10, lifeInk(id, age), [
        '...####..',
        '..#lhhh#.',
        '.#lhhhsh#',
        '.#hsssss#',
        '.#hs#s#s#',
        '..#rssr#.',
        '..#aba#..',
        '.#sbbs#..',
        '..#ddd#..',
        stride ? '.##..##..' : '..#.##...',
      ]);
    g.restore();
  }
  if (ill)
    pts(x + 2, y - (age < 3 ? 13 : age < 18 ? 15 : 18), { w: '#fffde7', r: '#d53243' }, [
      '.www.',
      'wwrww',
      'wrrrw',
      'wwrww',
      '.www.',
    ]);
}
