// A social card (Open Graph / Twitter), 1200 x 630: the base identity at its plainest.
import * as B from '../tools/lib/index.mjs';

export const meta = {
  title: 'Social card',
  use: 'The link preview for the site and repository: Desktop Blue, the sun in the corner, the horizontal lockup, the tagline and the short descriptor.',
  theme: 'base',
};

export default () => {
  const P = B.PALETTE, W = 1200, H = 630;
  // The sun rises from the bottom-left corner, on a 10-pixel grid.
  const sun = B.sun({ x: 0, y: H - 300, w: 520, h: 300, px: 10, r: 27, cx: 9 });
  const lock = B.lockupH({ u: 4 });
  // The sun's disc reaches x = 360, so the text starts clear of it.
  const lx = 480, ly = 194;
  const ty = ly + lock.h + 40;
  // Sky is for large text only, so the small descriptor is cream.
  const tagline = B.pixelText('The OG Operating System', { face: 'label', px: 4, x: lx, y: ty, fill: P.sky });
  const desc = B.pixelText('32-bit, for real and virtual PCs', { face: 'label', px: 2, x: lx, y: ty + tagline.h + 24, fill: P.cream });
  return B.svgDoc(W, H, sun + B.group(lock.svg, `transform="translate(${lx} ${ly})"`) + tagline.svg + desc.svg, {
    bg: P.blue, crisp: true, title: 'OgOs: The OG Operating System',
  });
};
