(function () {
  'use strict';

  var W = 1280, H = 680, BENCH = 130, F_MIN = 4, F_MAX = 30;
  var LENS_R_MIN = 1.8, LENS_R_MAX = 7.5;
  var PREVIEW_W = 230, PREVIEW_H = 220;
  var FONT = '"Microsoft YaHei","PingFang SC","Noto Sans SC","Noto Sans CJK SC",sans-serif';

  var cvs = document.getElementById('scene');
  var ctx = cvs.getContext('2d');

  var g = {
    objX: 28, lensX: 58, screenX: 73, f: 10, objH: 2.5, lensR: 3.4,
    showRays: true, showRay1: true, showRay2: true, showRay3: true,
    showNormal: false, showGuides: true, showScreen: true,
    srcType: 0, showPreview: true,
    previewX: W - PREVIEW_W - 18, previewY: 280,
    previewDragDX: 0, previewDragDY: 0,
    drag: 'none', fullscreen: false,
    toast: '', toastUntil: 0
  };
  var L = {};
  var R = {};

  function clamp(v, a, b) { return v < a ? a : (v > b ? b : v); }

  function f1(v) {
    var neg = v < 0, a = Math.abs(v), s = a * 10;
    var r = Math.floor(s + 0.5 + 1e-9);
    if (Math.abs(s - Math.floor(s) - 0.5) < 1e-9 && (r % 2) === 1) r -= 1;
    return (neg ? '-' : '') + (r / 10).toFixed(1);
  }

  function computeLayout() {
    var left = 10, scale = (W - 20) / BENCH;
    var top = 64, bottom = H - 118;
    var axisY = top + Math.trunc((bottom - top) * 0.60);
    L = { left: left, scale: scale, top: top, bottom: bottom, axisY: axisY };
  }

  function buildRects() {
    R.btnRays = { x: 24, y: H - 104, w: 152, h: 32 };
    R.btnReset = { x: 188, y: H - 104, w: 100, h: 32 };
    R.btnHelp = { x: 300, y: H - 104, w: 100, h: 32 };
    R.btnFull = { x: 412, y: H - 104, w: 100, h: 32 };
    R.btnCopy = { x: 524, y: H - 104, w: 100, h: 32 };
    R.btnSource = { x: 636, y: H - 104, w: 132, h: 32 };
    R.btnScreen = { x: 780, y: H - 104, w: 100, h: 32 };
    R.btnParams = { x: 892, y: H - 104, w: 100, h: 32 };
    R.slider = { x: 230, y: H - 60, w: W - 60 - 230, h: 32 };
    var rowX = W - 304 + 10, rowW = (W - 26) - rowX;
    R.optRays = { x: rowX, y: 108, w: rowW, h: 22 };
    R.optRay1 = { x: rowX, y: 130, w: rowW, h: 22 };
    R.optRay2 = { x: rowX, y: 152, w: rowW, h: 22 };
    R.optRay3 = { x: rowX, y: 174, w: rowW, h: 22 };
    R.optNormal = { x: rowX, y: 196, w: rowW, h: 22 };
    R.optGuides = { x: rowX, y: 218, w: rowW, h: 22 };
    R.optPreview = { x: rowX, y: 240, w: rowW, h: 22 };
    R.preview = { x: g.previewX, y: g.previewY, w: PREVIEW_W, h: PREVIEW_H };
    R.previewHeader = { x: g.previewX, y: g.previewY, w: PREVIEW_W, h: 34 };
  }

  function X2S(x) { return Math.round(L.left + x * L.scale); }
  function S2X(px) { return (px - L.left) / L.scale; }
  function Y2S(y) {
    var v = y * L.scale;
    return L.axisY - Math.trunc(v + (y >= 0 ? 0.5 : -0.5));
  }
  function hit(p, r) { return p.x >= r.x && p.x <= r.x + r.w && p.y >= r.y && p.y <= r.y + r.h; }

  function compute() {
    var c = { u: g.lensX - g.objX, v: 0, m: 0, hi: 0, state: 0 };
    if (c.u <= 0.01) return c;
    if (Math.abs(c.u - g.f) < 0.04) return c;
    c.v = c.u * g.f / (c.u - g.f);
    c.m = Math.abs(c.v / c.u);
    c.hi = -g.objH * (c.v / c.u);
    c.state = c.v > 0 ? 1 : 2;
    return c;
  }

  /* ---------- 2D helpers ---------- */

  function fill(x, y, w, h, color) {
    ctx.fillStyle = color;
    ctx.fillRect(x, y, w, h);
  }

  function line(x1, y1, x2, y2, color, lw) {
    ctx.save();
    ctx.strokeStyle = color;
    ctx.lineWidth = lw || 1;
    ctx.beginPath();
    ctx.moveTo(x1, y1);
    ctx.lineTo(x2, y2);
    ctx.stroke();
    ctx.restore();
  }

  function dash(x1, y1, x2, y2, color, lw) {
    ctx.save();
    ctx.strokeStyle = color;
    ctx.lineWidth = lw || 1;
    ctx.setLineDash([6, 4]);
    ctx.beginPath();
    ctx.moveTo(x1, y1);
    ctx.lineTo(x2, y2);
    ctx.stroke();
    ctx.restore();
  }

  function roundBox(x, y, w, h, r, fillColor, strokeColor, lw) {
    r = Math.min(r, w / 2, h / 2);
    ctx.save();
    ctx.beginPath();
    ctx.moveTo(x + r, y);
    ctx.arcTo(x + w, y, x + w, y + h, r);
    ctx.arcTo(x + w, y + h, x, y + h, r);
    ctx.arcTo(x, y + h, x, y, r);
    ctx.arcTo(x, y, x + w, y, r);
    ctx.closePath();
    if (fillColor) { ctx.fillStyle = fillColor; ctx.fill(); }
    if (strokeColor) { ctx.strokeStyle = strokeColor; ctx.lineWidth = lw || 1; ctx.stroke(); }
    ctx.restore();
  }

  function text(s, x, y, color, size, weight, align, maxW) {
    ctx.save();
    ctx.font = (weight || 400) + ' ' + (size || 15) + 'px ' + FONT;
    ctx.fillStyle = color;
    ctx.textBaseline = 'top';
    ctx.textAlign = align || 'left';
    if (maxW) ctx.fillText(s, x, y, maxW);
    else ctx.fillText(s, x, y);
    ctx.restore();
  }

  function textC(s, cx, y, color, size, weight, maxW) {
    text(s, cx, y, color, size, weight, 'center', maxW);
  }
  function textR(s, rx, y, color, size, weight, maxW) {
    text(s, rx, y, color, size, weight, 'right', maxW);
  }

  function parseHex(c) {
    if (c.charAt(0) === '#') {
      var h = c.slice(1);
      if (h.length === 3) h = h[0] + h[0] + h[1] + h[1] + h[2] + h[2];
      return [parseInt(h.slice(0, 2), 16), parseInt(h.slice(2, 4), 16), parseInt(h.slice(4, 6), 16)];
    }
    return [0, 0, 0];
  }
  function blend(a, b, t) {
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    var A = parseHex(a), B = parseHex(b);
    return 'rgb(' + Math.round(A[0] + (B[0] - A[0]) * t) + ',' +
      Math.round(A[1] + (B[1] - A[1]) * t) + ',' +
      Math.round(A[2] + (B[2] - A[2]) * t) + ')';
  }

  function checkbox(x, y, checked, enabled) {
    var fillC = (checked && enabled) ? '#2563eb' : (enabled ? '#ffffff' : '#f8fafc');
    var border = enabled ? '#94a3b8' : '#cbd5e1';
    roundBox(x, y, 14, 14, 3, fillC, border, 1);
    if (checked && enabled) {
      ctx.save();
      ctx.strokeStyle = '#ffffff';
      ctx.lineWidth = 2;
      ctx.lineJoin = 'round';
      ctx.beginPath();
      ctx.moveTo(x + 3, y + 7);
      ctx.lineTo(x + 6, y + 10);
      ctx.lineTo(x + 11, y + 4);
      ctx.stroke();
      ctx.restore();
    }
  }

  /* ---------- scene drawing ---------- */

  function drawGrid() {
    for (var cm = 0; cm <= BENCH; cm += 5) {
      var x = X2S(cm);
      line(x, L.top, x, L.bottom, '#ebf1f8', 1);
    }
    for (var ym = -40; ym <= 40; ym += 5) {
      var y = Y2S(ym);
      if (y >= L.top && y <= L.bottom) line(0, y, W, y, '#f0f5fa', 1);
    }
  }

  function drawAxis() {
    line(0, L.axisY, W - 18, L.axisY, '#94a3b8', 1);
    ctx.save();
    ctx.fillStyle = '#94a3b8';
    ctx.beginPath();
    ctx.moveTo(W - 6, L.axisY);
    ctx.lineTo(W - 18, L.axisY - 4);
    ctx.lineTo(W - 18, L.axisY + 4);
    ctx.closePath();
    ctx.fill();
    ctx.restore();
    text('主光轴', X2S(1.0), L.axisY - 24, '#94a3b8', 15);
    if (g.showGuides) {
      var ry = L.bottom - 24;
      line(L.left, ry, W - 10, ry, '#cbd5e1', 1);
      for (var cm = 0; cm <= 130; cm += 10) {
        var px = X2S(cm);
        line(px, ry, px, ry + 5, '#94a3b8', 1);
        textC(String(cm), px, ry - 18, '#94a3b8', 15);
      }
    }
  }

  function dimLine(x1, x2, y, label, color, labelBelow) {
    if (Math.abs(x2 - x1) < 4) return;
    line(x1, y, x2, y, color, 1);
    line(x1, y - 4, x1, y + 4, color, 1);
    line(x2, y - 4, x2, y + 4, color, 1);
    textC(label, Math.trunc((x1 + x2) / 2), labelBelow ? y + 4 : y - 19, color, 15);
  }

  function drawDimensions(c) {
    var yU = L.axisY + Math.trunc(3.7 * L.scale);
    var yV = L.axisY + Math.trunc(6.2 * L.scale);
    dimLine(X2S(g.objX), X2S(g.lensX), yU, 'u = ' + c.u.toFixed(1) + ' cm', '#94a3b8', false);
    if (c.state !== 0) {
      dimLine(X2S(g.lensX + c.v), X2S(g.lensX), yV, 'v = ' + c.v.toFixed(1) + ' cm',
        c.state === 2 ? '#c2410c' : '#94a3b8', true);
    }
  }

  function drawFocal() {
    var marks = [-g.f, g.f, -2 * g.f, 2 * g.f];
    var labels = ['F', 'F′', '2F', '2F′'];
    var lx = X2S(g.lensX);
    for (var i = 0; i < 4; i++) {
      var xw = g.lensX + marks[i];
      if (xw < 0.5 || xw > BENCH - 0.5) continue;
      var px = X2S(xw);
      if (Math.abs(px - lx) < 10) continue;
      line(px, L.axisY - 5, px, L.axisY + 5, '#64748b', 1);
      textC(labels[i], px, L.axisY - 24, '#64748b', 15);
    }
  }

  function lensPath(lx, hh, bulge) {
    var pts = [], i, t;
    for (i = 0; i <= 40; i++) {
      t = -1 + 2 * i / 40;
      pts.push([lx - Math.trunc(bulge * (1 - t * t)), L.axisY + Math.trunc(t * hh)]);
    }
    for (i = 40; i >= 0; i--) {
      t = -1 + 2 * i / 40;
      pts.push([lx + Math.trunc(bulge * (1 - t * t)), L.axisY + Math.trunc(t * hh)]);
    }
    ctx.beginPath();
    ctx.moveTo(pts[0][0], pts[0][1]);
    for (i = 1; i < pts.length; i++) ctx.lineTo(pts[i][0], pts[i][1]);
    ctx.closePath();
    return pts;
  }

  function drawLens() {
    var lx = X2S(g.lensX);
    var hh = Math.trunc(g.lensR * L.scale);
    var bulge = Math.max(7, Math.trunc(1.25 * L.scale));
    ctx.save();
    lensPath(lx, hh, bulge);
    var gr = ctx.createLinearGradient(lx - bulge, 0, lx + bulge, 0);
    gr.addColorStop(0, '#bfdbfe');
    gr.addColorStop(0.5, '#f5faff');
    gr.addColorStop(1, '#bfdbfe');
    ctx.fillStyle = gr;
    ctx.fill();
    ctx.strokeStyle = '#3b82f6';
    ctx.lineWidth = 2;
    ctx.stroke();
    ctx.restore();
    dash(lx, L.axisY - hh, lx, L.axisY + hh, '#93c5fd', 1);
    line(lx - 12, L.axisY - hh, lx + 12, L.axisY - hh, '#2563eb', 4);
    line(lx - 12, L.axisY + hh, lx + 12, L.axisY + hh, '#2563eb', 4);
    textC('凸透镜（拖上下边调口径）', lx, L.axisY - hh - 26, '#2563eb', 18, 700);
  }

  function tagText(x, y, s, color, size, weight) {
    ctx.save();
    ctx.font = (weight || 400) + ' ' + (size || 15) + 'px ' + FONT;
    var w = ctx.measureText(s).width;
    ctx.restore();
    roundBox(x - 5, y - 2, w + 10, 22, 5, '#ffffff', '#e2e8f0', 1);
    text(s, x, y, color, size, weight);
  }

  function drawNormals(c) {
    var lx = X2S(g.lensX);
    var hh = Math.trunc(g.lensR * L.scale);
    var ext = Math.trunc(3.2 * L.scale);
    dash(lx, L.axisY - hh, lx, L.axisY + hh, '#cbd5e1', 1);
    var ys = [];
    if (g.showRay1) ys.push(L.axisY - Math.trunc(g.objH * L.scale));
    var y3 = -g.objH * g.f / (c.u - g.f);
    if (g.showRay3 && Math.abs(y3) <= g.lensR * 0.95) ys.push(Y2S(y3));
    for (var i = 0; i < ys.length; i++) {
      var y = ys[i];
      dash(lx - ext, y, lx + ext, y, '#64748b', 1);
      if (i === 0) {
        line(lx, y - 8, lx + 8, y - 8, '#64748b', 1);
        line(lx + 8, y - 8, lx + 8, y, '#64748b', 1);
        tagText(lx + ext + 8, y - 21, '法线', '#475569', 15);
      }
    }
  }

  function rayArrow(x1, y1, x2, y2, t, color) {
    var dx = x2 - x1, dy = y2 - y1;
    var len = Math.sqrt(dx * dx + dy * dy);
    if (len < 18) return;
    var ux = dx / len, uy = dy / len;
    var px = x1 + dx * t, py = y1 + dy * t;
    ctx.save();
    ctx.fillStyle = color;
    ctx.strokeStyle = color;
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(px + ux * 8, py + uy * 8);
    ctx.lineTo(px - ux * 3 - uy * 4, py - uy * 3 + ux * 4);
    ctx.lineTo(px - ux * 3 + uy * 4, py - uy * 3 - ux * 4);
    ctx.closePath();
    ctx.fill();
    ctx.restore();
  }

  function raySeg(x1, y1, x2, y2, color, lw, arrowT) {
    line(x1, y1, x2, y2, color, lw);
    if (arrowT >= 0) rayArrow(x1, y1, x2, y2, arrowT, color);
  }

  function drawRays(c) {
    var ox = X2S(g.objX), oy = L.axisY - Math.trunc(g.objH * L.scale);
    var lx = X2S(g.lensX), rx = W - 6;
    var screenPx = X2S(g.screenX) - 8;
    if (screenPx < rx) rx = screenPx;
    if (rx < lx + 2) rx = lx + 2;
    var ix = X2S(g.lensX + c.v);
    var iy = L.axisY - Math.trunc(c.hi * L.scale);
    var c1 = '#f59e0b', c2 = '#10b981', c3 = '#3b82f6';

    if (g.showRay1) {
      raySeg(ox, oy, lx, oy, c1, 2, 0.55);
      if (g.f > 0.1) {
        var yEnd = oy + (L.axisY - oy) * (rx - lx) / (g.f * L.scale);
        if (yEnd > -20000 && yEnd < 20000)
          raySeg(lx, oy, rx, yEnd, c1, 2, 0.55);
      }
    }
    if (g.showRay2) {
      var slope = (L.axisY - oy) / (lx - ox);
      var yEnd2 = L.axisY + slope * (rx - lx);
      raySeg(ox, oy, lx, L.axisY, c2, 2, 0.55);
      if (yEnd2 > -20000 && yEnd2 < 20000)
        raySeg(lx, L.axisY, rx, yEnd2, c2, 2, 0.50);
    }
    var y3 = -g.objH * g.f / (c.u - g.f);
    var py3 = Y2S(y3);
    if (g.showRay3 && Math.abs(y3) <= g.lensR * 0.95) {
      raySeg(ox, oy, lx, py3, c3, 2, 0.55);
      raySeg(lx, py3, rx, py3, c3, 2, 0.50);
    }
    if (c.state === 2) {
      if (g.showRay1) dash(lx, oy, ix, iy, '#fbbf24', 1);
      if (g.showRay2) dash(lx, L.axisY, ix, iy, '#6ee7b7', 1);
      if (g.showRay3 && Math.abs(y3) <= g.lensR * 0.95) dash(lx, py3, ix, iy, '#93c5fd', 1);
    }
  }

  function arrowC(x, yBase, yTip, color, width, isDash) {
    var dir = (yTip < yBase) ? -1 : 1;
    var len = Math.abs(yTip - yBase);
    var ah = Math.min(11 + width * 2, Math.trunc(len * 2 / 3));
    if (ah < 4) ah = 4;
    var aw = Math.min(6 + width, Math.trunc(ah * 3 / 5));
    if (aw < 3) aw = 3;
    if (isDash) {
      dash(x, yBase, x, yTip, color, 1);
      dash(x, yTip, x - aw, yTip - dir * ah, color, 1);
      dash(x, yTip, x + aw, yTip - dir * ah, color, 1);
    } else {
      line(x, yBase, x, yTip, color, width);
      line(x, yTip, x - aw, yTip - dir * ah, color, width);
      line(x, yTip, x + aw, yTip - dir * ah, color, width);
    }
  }

  function drawSourcePx(x, axisY, tipY, type, color, thick, isDash) {
    if (type === 0) {
      var h = Math.abs(tipY - axisY);
      if (h < 4) return;
      var dir = (tipY < axisY) ? 1 : -1;
      var w = Math.trunc(h * 62 / 100);
      if (w < 8) w = 8;
      var mid = Math.trunc((axisY + tipY) / 2);
      if (isDash) {
        dash(x, axisY, x, tipY, color, 1);
        dash(x, tipY, x + dir * w, tipY, color, 1);
        dash(x, mid, x + dir * Math.trunc(w * 2 / 3), mid, color, 1);
      } else {
        line(x, axisY, x, tipY, color, thick);
        line(x, tipY, x + dir * w, tipY, color, thick);
        line(x, mid, x + dir * Math.trunc(w * 2 / 3), mid, color, thick);
      }
    } else {
      arrowC(x, axisY, tipY, color, thick, isDash);
    }
  }

  function fillSourceShape(x, axisY, tipY, type, color) {
    var h = Math.abs(tipY - axisY);
    if (h < 3) return;
    var w = Math.trunc(h * 0.62); if (w < 6) w = 6;
    var t = Math.trunc(h * 0.16); if (t < 2) t = 2;
    var ytop = Math.min(axisY, tipY), ybot = Math.max(axisY, tipY);
    ctx.save();
    ctx.fillStyle = color;
    if (type === 0) {
      ctx.fillRect(x - t / 2, ytop, t, ybot - ytop);
      var dir = (tipY < axisY) ? 1 : -1;
      var xa = Math.min(x, x + dir * w), xb = Math.max(x, x + dir * w);
      ctx.fillRect(xa, tipY - t / 2, xb - xa, t);
      var mid = Math.trunc((axisY + tipY) / 2);
      var mxb = x + dir * Math.trunc(w * 2 / 3);
      var mxa = Math.min(x, mxb), mx2 = Math.max(x, mxb);
      ctx.fillRect(mxa, mid - t / 2, mx2 - mxa, t);
    } else {
      ctx.fillRect(x - t / 2, ytop, t, ybot - ytop);
      var ah = Math.trunc(h * 0.35); if (ah > h) ah = h;
      var aw = Math.trunc(ah * 0.6) + 2;
      var dir2 = (tipY < axisY) ? 1 : -1;
      ctx.beginPath();
      ctx.moveTo(x, tipY);
      ctx.lineTo(x - aw, tipY + dir2 * ah);
      ctx.lineTo(x + aw, tipY + dir2 * ah);
      ctx.closePath();
      ctx.fill();
    }
    ctx.restore();
  }

  function drawDefocusShape(x, axisY, tipY, type, color, thick, blurPx, alpha, bg) {
    if (alpha <= 0.01) return;
    if (blurPx < 0.8) {
      fillSourceShape(x, axisY, tipY, type, alpha >= 0.99 ? color : blend(bg, color, alpha));
      return;
    }
    var n = 140;
    for (var i = 0; i < n; i++) {
      var rr = Math.sqrt((i + 0.5) / n);
      var ang = i * 2.399963229728653;
      var dx = Math.trunc(blurPx * rr * Math.cos(ang));
      var dy = Math.trunc(blurPx * rr * Math.sin(ang));
      var a = alpha * 0.085 * (1.0 - 0.45 * rr);
      var c2 = blend(bg, color, clamp(a, 0, 1));
      fillSourceShape(x + dx, axisY + dy, tipY + dy, type, c2);
    }
    fillSourceShape(x, axisY, tipY, type, blend(bg, color, clamp(alpha * 0.35, 0, 1)));
  }

  function drawBlurredSource(x, axisY, tipY, type, color, thick, blurPx) {
    if (blurPx < 1) { drawSourcePx(x, axisY, tipY, type, color, thick, false); return; }
    for (var i = 0; i < 9; i++) {
      var t = 0.10 + 0.10 * (i % 4);
      var c2 = blend('#ffffff', color, t);
      var dx = ((i % 3) - 1) * Math.trunc(blurPx / 2);
      var dy = (Math.floor(i / 3) % 3 - 1) * Math.trunc(blurPx / 2);
      drawSourcePx(x + dx, axisY + dy, tipY + dy, type, c2, thick + 1, false);
    }
    drawSourcePx(x, axisY, tipY, type, blend('#ffffff', color, 0.48), 2, false);
  }

  var _blurCv = null;
  function blurredShapeBlit(x, axisY, tipY, type, color, blurPx, alpha, bg) {
    if (alpha <= 0.005) return;
    var h = Math.abs(tipY - axisY);
    if (h < 3) return;
    if (blurPx < 0.6) {
      fillSourceShape(x, axisY, tipY, type, blend(bg, color, alpha));
      return;
    }
    var w = Math.trunc(h * 0.62); if (w < 6) w = 6;
    var pad = Math.trunc(blurPx * 1.9) + 10;
    var left = x - w - pad, right = x + w + pad;
    var top = Math.min(axisY, tipY) - pad, bot = Math.max(axisY, tipY) + pad;
    var bw = right - left, bh = bot - top;
    if (bw < 4 || bh < 4 || bw > 520 || bh > 520) return;
    if (!_blurCv) _blurCv = document.createElement('canvas');
    var oc = _blurCv;
    if (oc.width < bw) oc.width = bw;
    if (oc.height < bh) oc.height = bh;
    var octx = oc.getContext('2d');
    octx.setTransform(1, 0, 0, 1, 0, 0);
    octx.fillStyle = '#000000';
    octx.fillRect(0, 0, bw, bh);
    var realCtx = ctx;
    ctx = octx;
    fillSourceShape(x - left, axisY - top, tipY - top, type, '#ffffff');
    ctx = realCtx;
    var img = octx.getImageData(0, 0, bw, bh);
    var d = img.data, n = bw * bh;
    var a = new Float32Array(n), tmp = new Float32Array(n);
    for (var i = 0; i < n; i++) a[i] = d[i * 4] > 127 ? 1 : 0;
    var rad = Math.trunc(blurPx * 0.55);
    if (rad < 1) rad = 1;
    if (rad > 80) rad = 80;
    for (var pass = 0; pass < 3; pass++) {
      for (var y = 0; y < bh; y++) {
        var sum = 0, cnt = 0, row = y * bw;
        for (var x2 = 0; x2 <= rad && x2 < bw; x2++) { sum += a[row + x2]; cnt++; }
        for (var x2 = 0; x2 < bw; x2++) {
          tmp[row + x2] = sum / cnt;
          var add = x2 + rad + 1;
          if (add < bw) { sum += a[row + add]; cnt++; }
          var rem = x2 - rad;
          if (rem >= 0) { sum -= a[row + rem]; cnt--; }
        }
      }
      for (var x2 = 0; x2 < bw; x2++) {
        var sum2 = 0, cnt2 = 0;
        for (var y = 0; y <= rad && y < bh; y++) { sum2 += tmp[y * bw + x2]; cnt2++; }
        for (var y = 0; y < bh; y++) {
          a[y * bw + x2] = sum2 / cnt2;
          var add2 = y + rad + 1;
          if (add2 < bh) { sum2 += tmp[add2 * bw + x2]; cnt2++; }
          var rem2 = y - rad;
          if (rem2 >= 0) { sum2 -= tmp[rem2 * bw + x2]; cnt2--; }
        }
      }
    }
    var amax = 0;
    for (var i = 0; i < n; i++) if (a[i] > amax) amax = a[i];
    var inv = amax > 0.0001 ? 1 / amax : 1;
    var cRGB = parseHex(color), bRGB = parseHex(bg);
    for (var i = 0; i < n; i++) {
      var al = clamp(a[i] * inv * alpha, 0, 1);
      d[i * 4] = Math.round(cRGB[0] * al + bRGB[0] * (1 - al));
      d[i * 4 + 1] = Math.round(cRGB[1] * al + bRGB[1] * (1 - al));
      d[i * 4 + 2] = Math.round(cRGB[2] * al + bRGB[2] * (1 - al));
      d[i * 4 + 3] = 255;
    }
    octx.putImageData(img, 0, 0);
    ctx.drawImage(oc, 0, 0, bw, bh, left, top, bw, bh);
  }

  function drawObject() {
    var ox = X2S(g.objX);
    var h = Math.trunc(g.objH * L.scale);
    var tip = L.axisY - h;
    var w = g.srcType === 0 ? Math.trunc(h * 62 / 100) : 0;
    var cx = ox + Math.trunc(w / 2);
    ctx.save();
    ctx.fillStyle = '#fee2e2';
    ctx.beginPath();
    ctx.arc(cx, tip, 10, 0, Math.PI * 2);
    ctx.fill();
    ctx.restore();
    drawSourcePx(ox, L.axisY, tip, g.srcType, '#dc2626', 5, false);
    ctx.save();
    ctx.fillStyle = '#dc2626';
    ctx.beginPath();
    ctx.arc(ox, L.axisY, 3, 0, Math.PI * 2);
    ctx.fill();
    ctx.restore();
    textC(g.srcType === 0 ? '光源 F' : '光源', cx, tip - 30, '#dc2626', 18, 700);
  }

  function screenStatus(c) {
    if (c.state === 1) {
      var d = g.screenX - g.lensX;
      if (Math.abs(c.hi) > 9.0) return ['像超出光屏', '#c2410c'];
      if (Math.abs(d - c.v) <= 0.3) return ['清晰', '#16a34a'];
      return ['模糊', '#c2410c'];
    }
    if (c.state === 2) return ['无实像', '#94a3b8'];
    return ['不成像', '#94a3b8'];
  }

  function drawScreen(c, focused) {
    var sx = X2S(g.screenX);
    var sh = Math.trunc(9.0 * L.scale);
    var top = L.axisY - sh, bot = L.axisY + sh;
    fill(sx - 6, top + 2, 20, bot - top, '#e2e8f0');
    fill(sx - 8, top, 16, bot - top, '#ffffff');
    line(sx - 8, top, sx + 8, top, '#64748b', 2);
    line(sx - 8, bot, sx + 8, bot, '#64748b', 2);
    line(sx - 8, top, sx - 8, bot, '#94a3b8', 1);
    line(sx + 8, top, sx + 8, bot, '#94a3b8', 1);
    line(sx - 14, bot + 9, sx + 14, bot + 9, '#94a3b8', 2);
    line(sx, bot, sx, bot + 9, '#94a3b8', 2);
    textC('光屏', sx, top - 52, '#475569', 18, 700);
    if (focused) textC('清晰', sx, top - 27, '#16a34a', 15);
    else if (c.state === 1) textC('模糊', sx, top - 27, '#c2410c', 15);
    else if (c.state === 2) textC('无实像', sx, top - 27, '#94a3b8', 15);

    /* 光屏板上不再绘制投影效果，成像只在“光屏预览”中显示 */
  }

  function drawImage(c, focused) {
    if (c.state === 0) return;
    if (c.state === 1 && focused) return;
    var ix = X2S(g.lensX + c.v);
    var tip = L.axisY - Math.trunc(c.hi * L.scale);
    if (ix < -200 || ix > W + 200) return;
    drawSourcePx(ix, L.axisY, tip, g.srcType, '#ea580c', 3, c.state === 2);
    textC(c.state === 2 ? '虚像' : '像的位置', ix, c.hi > 0 ? tip - 26 : tip + 12, '#ea580c', 15);
  }

  function drawTitle() {
    text('凸透镜成像模拟器', 24, 14, '#0f172a', 28, 700);
    text('薄透镜公式  1/f = 1/u + 1/v　·　拖动探究', 26, 46, '#64748b', 15);
    textR('初中物理 · 光学实验　v1.4.1', W - 24, 24, '#94a3b8', 15);
  }

  function drawInfoPanel(c) {
    roundBox(19, 77, 390, 218, 12, '#e2e8f0', '#e2e8f0', 1);
    roundBox(16, 74, 390, 216, 12, '#ffffff', '#cbd5e1', 1);
    text('实时数据', 32, 84, '#0f172a', 20, 700);
    line(32, 112, 390, 112, '#e2e8f0', 1);
    var y = 118, step = 21, lx = 32, vx = 150;
    var rows = [];
    rows.push(['焦距 f', g.f.toFixed(1) + ' cm', '#0f172a', 19, 700]);
    rows.push(['透镜口径 D', (2 * g.lensR).toFixed(1) + ' cm（半径 ' + g.lensR.toFixed(1) + '）', '#0f172a', 19, 700]);
    rows.push(['物距 u', c.u.toFixed(1) + ' cm', '#0f172a', 19, 700]);
    rows.push(['像距 v', c.state === 0 ? '—' : c.v.toFixed(1) + ' cm', c.state === 2 ? '#c2410c' : '#0f172a', 19, 700]);
    rows.push(['放大率', c.state === 0 ? '—' : c.m.toFixed(2) + '×', '#0f172a', 19, 700]);
    rows.push(['物高/像高', c.state === 0 ? (g.objH.toFixed(1) + ' / — cm') : (g.objH.toFixed(1) + ' / ' + f1(Math.abs(c.hi)) + ' cm'), '#0f172a', 19, 700]);
    var nature, natureColor;
    if (c.state === 0) { nature = '不成像（u = f）'; natureColor = '#2563eb'; }
    else if (c.state === 2) { nature = '正立 · 放大 · 虚像'; natureColor = '#2563eb'; }
    else if (c.u > 2 * g.f + 0.25) { nature = '倒立 · 缩小 · 实像'; natureColor = '#c2410c'; }
    else if (Math.abs(c.u - 2 * g.f) <= 0.25) { nature = '倒立 · 等大 · 实像'; natureColor = '#c2410c'; }
    else { nature = '倒立 · 放大 · 实像'; natureColor = '#c2410c'; }
    rows.push(['像的性质', nature, natureColor, 15, 400]);
    var sc, scolor;
    if (c.state === 1) {
      var d = g.screenX - g.lensX;
      var dd = d - c.v;
      if (Math.abs(c.hi) > 9.0) { sc = '像超出光屏'; scolor = '#c2410c'; }
      else if (Math.abs(dd) <= 0.3) { sc = '清晰成像'; scolor = '#16a34a'; }
      else { sc = '模糊（离焦 ' + Math.abs(dd).toFixed(1) + ' cm）'; scolor = '#c2410c'; }
    } else if (c.state === 2) { sc = '无实像（虚像）'; scolor = '#64748b'; }
    else { sc = '无像'; scolor = '#64748b'; }
    rows.push(['光屏', sc, scolor, 15, 400]);
    for (var i = 0; i < rows.length; i++) {
      var row = rows[i];
      text(row[0], lx, y, '#475569', 15);
      text(row[1], vx, y, row[2], row[3], row[4], 'left', 246);
      y += step;
    }
  }

  function optionRow(row, checked, enabled, label, swatch, hasSwatch) {
    var x = row.x + 4, y = row.y + 2;
    checkbox(x, y, checked, enabled);
    var tc = enabled ? '#334155' : '#94a3b8';
    if (hasSwatch) {
      line(x + 22, y + 7, x + 44, y + 7, enabled ? swatch : '#cbd5e1', 2);
      text(label, x + 52, row.y, tc, 15);
    } else {
      text(label, x + 22, row.y, tc, 15);
    }
  }

  function drawOptions() {
    roundBox(W - 301, 77, 288, 202, 12, '#e2e8f0', '#e2e8f0', 1);
    roundBox(W - 304, 74, 288, 202, 12, '#ffffff', '#cbd5e1', 1);
    text('显示选项', W - 288, 84, '#0f172a', 20, 700);
    line(W - 288, 106, W - 32, 106, '#e2e8f0', 1);
    optionRow(R.optRays, g.showRays, true, '光路图', null, false);
    optionRow(R.optRay1, g.showRay1, g.showRays, '平行主光轴 → 过焦点', '#f59e0b', true);
    optionRow(R.optRay2, g.showRay2, g.showRays, '过光心 → 方向不变', '#10b981', true);
    optionRow(R.optRay3, g.showRay3, g.showRays, '过焦点 → 平行射出', '#3b82f6', true);
    optionRow(R.optNormal, g.showNormal, g.showRays, '显示折射法线', null, false);
    optionRow(R.optGuides, g.showGuides, true, '辅助线 / 标尺 / u·v', null, false);
    optionRow(R.optPreview, g.showPreview, true, '光屏预览浮窗', null, false);
  }

  function buttonRect(r, label, active) {
    if (active) roundBox(r.x, r.y, r.w, r.h, 8, '#2563eb', '#2563eb', 1);
    else roundBox(r.x, r.y, r.w, r.h, 8, '#ffffff', '#cbd5e1', 1);
    textC(label, r.x + r.w / 2, r.y + 7, active ? '#ffffff' : '#475569', 18, 700);
  }

  function drawBottom() {
    fill(0, H - 118, W, 118, '#f1f5f9');
    line(0, H - 118, W, H - 118, '#cbd5e1', 1);
    buttonRect(R.btnRays, g.showRays ? '光路图：开' : '光路图：关', g.showRays);
    buttonRect(R.btnReset, '重置', false);
    buttonRect(R.btnHelp, '说明', false);
    buttonRect(R.btnFull, g.fullscreen ? '退出全屏' : '全屏', false);
    buttonRect(R.btnCopy, (window.Android && window.Android.saveImage) ? '保存图像' : '复制图像', false);
    buttonRect(R.btnSource, g.srcType === 0 ? '光源：F' : '光源：箭头', false);
    buttonRect(R.btnScreen, g.showScreen ? '光屏：开' : '光屏：关', false);
    buttonRect(R.btnParams, '参数', false);

    var x0 = R.slider.x, x1 = x0 + R.slider.w;
    var cy = R.slider.y + Math.trunc(R.slider.h / 2);
    text('焦距 f = ' + g.f.toFixed(1) + ' cm', 24, cy - 12, '#2563eb', 18, 700);
    roundBox(x0, cy - 4, x1 - x0, 8, 8, '#cbd5e1', '#cbd5e1', 1);
    var frac = (g.f - F_MIN) / (F_MAX - F_MIN);
    var xk = x0 + Math.trunc((x1 - x0) * frac);
    if (xk > x0) roundBox(x0, cy - 4, xk - x0, 8, 8, '#2563eb', '#2563eb', 1);
    ctx.save();
    ctx.fillStyle = '#ffffff';
    ctx.strokeStyle = '#2563eb';
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.arc(xk, cy, 9, 0, Math.PI * 2);
    ctx.fill();
    ctx.stroke();
    ctx.restore();

    text('拖动：光源 / 透镜 / 光屏　·　拖透镜上下边调口径　·　光屏：开/关　·　参数：输入 f / u / v / D　·　滚轮：焦距　·　R：重置',
      24, H - 24, '#64748b', 15);
  }

  function drawPreview(c) {
    if (!g.showPreview) return;
    var x = g.previewX, y = g.previewY, w = PREVIEW_W, h = PREVIEW_H;
    roundBox(x + 2, y + 2, w, h, 12, '#e2e8f0', '#e2e8f0', 1);
    roundBox(x, y, w, h, 12, '#ffffff', '#cbd5e1', 1);
    text('光屏预览', x + 14, y + 7, '#0f172a', 20, 700);
    var st = screenStatus(c);
    textR(st[0], x + w - 14, y + 12, st[1], 15);
    line(x + 12, y + 34, x + w - 12, y + 34, '#e2e8f0', 1);

    var bx = x + 16, by = y + 44, bw = w - 32, bh = h - 58;
    roundBox(bx, by, bw, bh, 8, '#f8fafc', '#e2e8f0', 1);
    var sw = 120, sh2 = bh - 16;
    var sx0 = bx + Math.trunc((bw - sw) / 2), sy0 = by + 8;
    fill(sx0 + 2, sy0 + 2, sw, sh2, '#e2e8f0');
    roundBox(sx0, sy0, sw, sh2, 2, '#ffffff', '#cbd5e1', 1);

    if (c.state === 1) {
      var d = g.screenX - g.lensX;
      var blurCm = g.lensR * Math.abs(d - c.v) / (Math.abs(c.v) > 0.05 ? Math.abs(c.v) : 0.05);
      if (blurCm > 12) blurCm = 12;
      var pxPerCm;
      if (Math.abs(c.hi) < 7.2 && Math.abs(c.hi) > 0.1) pxPerCm = sh2 * 0.40 / Math.abs(c.hi);
      else pxPerCm = sh2 / 18.0;
      var cy = sy0 + Math.trunc(sh2 / 2);
      var baseY = cy;
      var tipY = cy - Math.trunc(c.hi * pxPerCm);
      var imgH = Math.abs(tipY - baseY);
      var blurPx = blurCm * pxPerCm;
      var maxBlur = imgH * 0.35;
      if (maxBlur > sh2 * 0.35) maxBlur = sh2 * 0.35;
      if (blurPx > maxBlur) blurPx = maxBlur;
      var q = blurCm / (3.0 * g.lensR);
      var atten = 1.0 / (1.0 + q * q);
      if (atten < 0.45) atten = 0.45;
      var drawX = sx0 + Math.trunc(sw / 2);
      if (g.srcType === 0) {
        var hh = Math.abs(tipY - baseY);
        var fw = Math.trunc(hh * 62 / 100);
        if (fw < 8) fw = 8;
        var dir = (tipY < baseY) ? 1 : -1;
        drawX -= Math.trunc(dir * fw / 2);
      }
      /* 1) 溢出光屏的柔和光晕 */
      ctx.save();
      ctx.beginPath();
      ctx.rect(bx + 1, by + 1, bw - 2, bh - 2);
      ctx.clip();
      blurredShapeBlit(drawX, baseY, tipY, g.srcType, '#0d9488', blurPx, atten * 0.55, '#f8fafc');
      ctx.restore();
      /* 2) 重画白屏，再画屏内截取的像 */
      roundBox(sx0, sy0, sw, sh2, 2, '#ffffff', '#cbd5e1', 1);
      ctx.save();
      ctx.beginPath();
      ctx.rect(sx0 + 1, sy0 + 1, sw - 2, sh2 - 2);
      ctx.clip();
      blurredShapeBlit(drawX, baseY, tipY, g.srcType, '#0d9488', blurPx, atten, '#ffffff');
      ctx.restore();
    } else if (c.state === 2) {
      textC('虚像', sx0 + Math.trunc(sw / 2), sy0 + Math.trunc(sh2 / 2) - 12, '#94a3b8', 15);
      textC('光屏不能承接', sx0 + Math.trunc(sw / 2), sy0 + Math.trunc(sh2 / 2) + 12, '#94a3b8', 15);
    } else {
      textC('无像', sx0 + Math.trunc(sw / 2), sy0 + Math.trunc(sh2 / 2), '#94a3b8', 15);
    }
  }

  function drawToast() {
    if (!g.toast || Date.now() > g.toastUntil) return;
    ctx.save();
    ctx.font = '400 15px ' + FONT;
    var w = ctx.measureText(g.toast).width + 36;
    ctx.restore();
    var x = Math.trunc((W - w) / 2), y = L.bottom - 52;
    roundBox(x, y, w, 34, 10, '#0f172a', '#0f172a', 1);
    textC(g.toast, W / 2, y + 8, '#ffffff', 15);
  }

  function draw() {
    computeLayout();
    buildRects();
    ctx.clearRect(0, 0, W, H);
    fill(0, 0, W, H, '#f6f8fb');
    var c = compute();
    var focused = false;
    if (c.state === 1 && g.showScreen) {
      var d = g.screenX - g.lensX;
      focused = Math.abs(d - c.v) <= 0.3 && Math.abs(c.hi) <= 9.0;
    }
    ctx.save();
    ctx.beginPath();
    ctx.rect(0, L.top, W, L.bottom - L.top);
    ctx.clip();
    drawGrid();
    drawAxis();
    if (g.showGuides) { drawFocal(); drawDimensions(c); }
    drawLens();
    if (g.showNormal && g.showRays) drawNormals(c);
    if (g.showRays) drawRays(c);
    drawObject();
    if (g.showScreen) drawScreen(c, focused);
    drawImage(c, focused);
    ctx.restore();
    drawTitle();
    drawInfoPanel(c);
    drawOptions();
    drawBottom();
    drawPreview(c);
    drawToast();
  }

  var raf = 0;
  function schedule() {
    if (raf) return;
    raf = requestAnimationFrame(function () { raf = 0; draw(); });
  }

  function toast(msg) {
    g.toast = msg;
    g.toastUntil = Date.now() + 2300;
    schedule();
    setTimeout(schedule, 2400);
  }

  /* ---------- interaction ---------- */

  function resetSim() {
    g.objX = 28; g.lensX = 58; g.screenX = 73; g.f = 10; g.objH = 2.5; g.lensR = 3.4;
    g.showRays = true; g.showRay1 = true; g.showRay2 = true; g.showRay3 = true;
    g.showNormal = false; g.showGuides = true; g.srcType = 0; g.showPreview = true; g.showScreen = true;
    g.drag = 'none';
    schedule();
  }

  function setFFromX(px) {
    var x0 = R.slider.x, x1 = x0 + R.slider.w;
    var frac = clamp((px - x0) / (x1 - x0), 0, 1);
    var f = F_MIN + frac * (F_MAX - F_MIN);
    f = Math.floor(f * 2 + 0.5) / 2;
    g.f = clamp(f, F_MIN, F_MAX);
  }

  function hitObject(p) {
    var ox = X2S(g.objX);
    var h = Math.trunc(g.objH * L.scale);
    var tip = L.axisY - h;
    var w = g.srcType === 0 ? Math.trunc(h * 62 / 100) : 0;
    var x1 = ox - 12, x2 = ox + w + 12;
    if (p.x >= x1 && p.x <= x2 && p.y >= tip - 24 && p.y <= tip + 3) return 2;
    if (p.x >= x1 && p.x <= x2 && p.y > tip + 3 && p.y <= L.axisY + 10) return 1;
    return 0;
  }

  function hitLens(p) {
    var lx = X2S(g.lensX), hh = Math.trunc(g.lensR * L.scale);
    return Math.abs(p.x - lx) <= 26 && p.y >= L.axisY - hh && p.y <= L.axisY + hh;
  }

  function hitLensEdge(p) {
    var lx = X2S(g.lensX), hh = Math.trunc(g.lensR * L.scale);
    if (Math.abs(p.x - lx) > 26) return false;
    return Math.abs(p.y - (L.axisY - hh)) <= 10 || Math.abs(p.y - (L.axisY + hh)) <= 10;
  }

  function hitScreen(p) {
    var sx = X2S(g.screenX), sh = Math.trunc(9.2 * L.scale);
    return Math.abs(p.x - sx) <= 22 && p.y >= L.axisY - sh && p.y <= L.axisY + sh;
  }

  function clampPreview() {
    if (g.previewX < 8) g.previewX = 8;
    if (g.previewY < L.top + 4) g.previewY = L.top + 4;
    if (g.previewX + PREVIEW_W > W - 8) g.previewX = W - PREVIEW_W - 8;
    if (g.previewY + PREVIEW_H > L.bottom - 6) g.previewY = L.bottom - PREVIEW_H - 6;
  }

  function toVirtual(ev) {
    var r = cvs.getBoundingClientRect();
    return {
      x: (ev.clientX - r.left) * W / r.width,
      y: (ev.clientY - r.top) * H / r.height
    };
  }

  function onDown(ev) {
    ev.preventDefault();
    var p = toVirtual(ev);
    if (g.showPreview && hit(p, R.previewHeader)) {
      g.drag = 'preview';
      g.previewDragDX = p.x - g.previewX;
      g.previewDragDY = p.y - g.previewY;
      if (cvs.setPointerCapture) cvs.setPointerCapture(ev.pointerId);
      return;
    }
    if (g.showPreview && hit(p, R.preview)) return;

    if (hit(p, R.slider)) { g.drag = 'f'; setFFromX(p.x); schedule(); tryCapture(ev); return; }
    if (hit(p, R.btnRays)) { g.showRays = !g.showRays; schedule(); return; }
    if (hit(p, R.btnReset)) { resetSim(); return; }
    if (hit(p, R.btnHelp)) { openHelp(); return; }
    if (hit(p, R.btnFull)) { toggleFullscreen(); return; }
    if (hit(p, R.btnCopy)) { copyImage(); return; }
    if (hit(p, R.btnSource)) { g.srcType = g.srcType ? 0 : 1; schedule(); return; }
    if (hit(p, R.btnScreen)) { g.showScreen = !g.showScreen; schedule(); return; }
    if (hit(p, R.btnParams)) { openParamModal(); return; }
    if (hit(p, R.optRays)) { g.showRays = !g.showRays; schedule(); return; }
    if (g.showRays && hit(p, R.optRay1)) { g.showRay1 = !g.showRay1; schedule(); return; }
    if (g.showRays && hit(p, R.optRay2)) { g.showRay2 = !g.showRay2; schedule(); return; }
    if (g.showRays && hit(p, R.optRay3)) { g.showRay3 = !g.showRay3; schedule(); return; }
    if (g.showRays && hit(p, R.optNormal)) { g.showNormal = !g.showNormal; schedule(); return; }
    if (hit(p, R.optGuides)) { g.showGuides = !g.showGuides; schedule(); return; }
    if (hit(p, R.optPreview)) { g.showPreview = !g.showPreview; schedule(); return; }

    var oh = hitObject(p);
    if (oh === 2) { g.drag = 'objh'; tryCapture(ev); return; }
    if (oh === 1) { g.drag = 'obj'; tryCapture(ev); return; }
    if (hitLensEdge(p)) { g.drag = 'lensd'; tryCapture(ev); return; }
    if (hitLens(p)) { g.drag = 'lens'; tryCapture(ev); return; }
    if (hitScreen(p)) { g.drag = 'screen'; tryCapture(ev); return; }
  }

  function tryCapture(ev) {
    if (cvs.setPointerCapture) { try { cvs.setPointerCapture(ev.pointerId); } catch (e) {} }
  }

  function onMove(ev) {
    var p = toVirtual(ev);
    if (g.drag === 'none') { updateCursor(p); return; }
    ev.preventDefault();
    if (g.drag === 'objh') g.objH = clamp((L.axisY - p.y) / L.scale, 1.0, 4.0);
    else if (g.drag === 'obj') g.objX = clamp(S2X(p.x), 3.0, g.lensX - 2.0);
    else if (g.drag === 'lens') {
      var lo = Math.max(g.objX + 2.0, 30.0), hi = Math.min(g.screenX - 2.0, 100.0);
      if (hi > lo) g.lensX = clamp(S2X(p.x), lo, hi);
    } else if (g.drag === 'screen') g.screenX = clamp(S2X(p.x), g.lensX + 2.0, 127.0);
    else if (g.drag === 'lensd') g.lensR = clamp(Math.abs(p.y - L.axisY) / L.scale, LENS_R_MIN, LENS_R_MAX);
    else if (g.drag === 'f') setFFromX(p.x);
    else if (g.drag === 'preview') {
      g.previewX = p.x - g.previewDragDX;
      g.previewY = p.y - g.previewDragDY;
      clampPreview();
    }
    schedule();
  }

  function onUp(ev) {
    if (g.drag !== 'none') {
      g.drag = 'none';
      try { if (cvs.releasePointerCapture) cvs.releasePointerCapture(ev.pointerId); } catch (e) {}
      schedule();
    }
  }

  function updateCursor(p) {
    var cur = 'default';
    if (g.showPreview && hit(p, R.previewHeader)) cur = 'move';
    else if (g.showPreview && hit(p, R.preview)) cur = 'default';
    else if (hit(p, R.btnRays) || hit(p, R.btnReset) || hit(p, R.btnHelp) || hit(p, R.btnFull) ||
      hit(p, R.btnCopy) || hit(p, R.btnSource) || hit(p, R.btnScreen) || hit(p, R.btnParams) || hit(p, R.slider) ||
      hit(p, R.optRays) || hit(p, R.optRay1) || hit(p, R.optRay2) || hit(p, R.optRay3) ||
      hit(p, R.optNormal) || hit(p, R.optGuides) || hit(p, R.optPreview)) cur = 'pointer';
    else {
      var oh = hitObject(p);
      if (oh === 2) cur = 'ns-resize';
      else if (hitLensEdge(p)) cur = 'ns-resize';
      else if (oh === 1 || hitLens(p) || hitScreen(p)) cur = 'ew-resize';
    }
    cvs.style.cursor = cur;
  }

  function onWheel(ev) {
    ev.preventDefault();
    var p = toVirtual(ev);
    if (g.showPreview && hit(p, R.preview)) return;
    var delta = ev.deltaY < 0 ? 1 : -1;
    if (hitObject(p)) g.objH = clamp(g.objH + (delta > 0 ? 0.2 : -0.2), 1.0, 4.0);
    else if (hitLens(p) || hit(p, R.slider)) g.f = clamp(g.f + (delta > 0 ? 0.5 : -0.5), F_MIN, F_MAX);
    else return;
    schedule();
  }

  function onKey(ev) {
    var k = ev.key;
    if (k === ' ') { ev.preventDefault(); g.showRays = !g.showRays; schedule(); }
    else if (k === 'F11') { ev.preventDefault(); toggleFullscreen(); }
    else if (k === 'Escape' && g.fullscreen) { toggleFullscreen(); }
    else if (k === '1') { g.showRay1 = !g.showRay1; schedule(); }
    else if (k === '2') { g.showRay2 = !g.showRay2; schedule(); }
    else if (k === '3') { g.showRay3 = !g.showRay3; schedule(); }
    else if (k === 'n' || k === 'N') { g.showNormal = !g.showNormal; schedule(); }
    else if (k === 'g' || k === 'G') { g.showGuides = !g.showGuides; schedule(); }
    else if (k === 's' || k === 'S') { g.srcType = g.srcType ? 0 : 1; schedule(); }
    else if (k === 'p' || k === 'P') { g.showPreview = !g.showPreview; schedule(); }
    else if ((k === 'c' || k === 'C') && (ev.ctrlKey || ev.metaKey)) { ev.preventDefault(); copyImage(); }
    else if (k === 'r' || k === 'R') { resetSim(); }
    else if (k === '+' || k === '=') { g.f = clamp(g.f + 0.5, F_MIN, F_MAX); schedule(); }
    else if (k === '-') { g.f = clamp(g.f - 0.5, F_MIN, F_MAX); schedule(); }
  }

  function openParamModal() {
    var c = compute();
    var el = document.getElementById('paramModal');
    if (!el) return;
    document.getElementById('inF').value = g.f.toFixed(1);
    document.getElementById('inU').value = c.u.toFixed(1);
    document.getElementById('inV').value = c.state === 1 ? c.v.toFixed(1) : '';
    document.getElementById('inD').value = (2 * g.lensR).toFixed(1);
    el.style.display = 'flex';
  }
  function closeParamModal() {
    var el = document.getElementById('paramModal');
    if (el) el.style.display = 'none';
  }
  function applyParamModal() {
    var f = parseFloat(document.getElementById('inF').value);
    var u = parseFloat(document.getElementById('inU').value);
    var v = parseFloat(document.getElementById('inV').value);
    var D = parseFloat(document.getElementById('inD').value);
    if (isFinite(f)) g.f = clamp(f, F_MIN, F_MAX);
    if (isFinite(u) && u >= 1) g.objX = clamp(g.lensX - u, 3.0, g.lensX - 2.0);
    if (isFinite(v) && v >= 1) g.screenX = clamp(g.lensX + v, g.lensX + 2.0, 127.0);
    if (isFinite(D) && D >= LENS_R_MIN * 2) g.lensR = clamp(D / 2.0, LENS_R_MIN, LENS_R_MAX);
    closeParamModal();
    schedule();
  }

  function openHelp() {
    var el = document.getElementById('helpModal');
    if (el) el.style.display = 'flex';
  }
  function closeHelp() {
    var el = document.getElementById('helpModal');
    if (el) el.style.display = 'none';
  }

  function toggleFullscreen() {
    if (window.Android && window.Android.toggleFullscreen) {
      g.fullscreen = !g.fullscreen;
      window.Android.toggleFullscreen();
      schedule();
      return;
    }
    if (document.fullscreenElement) {
      document.exitFullscreen();
      g.fullscreen = false;
    } else if (document.documentElement.requestFullscreen) {
      document.documentElement.requestFullscreen().then(function () {
        g.fullscreen = true; schedule();
      }).catch(function () {});
    }
    schedule();
  }

  function downloadPng() {
    var a = document.createElement('a');
    a.download = 'convex-lens.png';
    a.href = cvs.toDataURL('image/png');
    a.click();
  }

  function copyImage() {
    if (window.Android && window.Android.saveImage) {
      try {
        window.Android.saveImage(cvs.toDataURL('image/png'));
        toast('图像已保存到相册');
      } catch (e) {
        toast('保存失败，请重试');
      }
      return;
    }
    if (navigator.clipboard && window.ClipboardItem) {
      cvs.toBlob(function (blob) {
        navigator.clipboard.write([new ClipboardItem({ 'image/png': blob })])
          .then(function () { toast('已复制到剪贴板，可粘贴到 Word / 画图 / PPT'); })
          .catch(function () { downloadPng(); toast('已下载图像文件'); });
      });
    } else {
      downloadPng();
      toast('已下载图像文件');
    }
  }

  function fit() {
    var vw = window.innerWidth, vh = window.innerHeight;
    var s = Math.min(vw / W, vh / H);
    cvs.style.width = Math.round(W * s) + 'px';
    cvs.style.height = Math.round(H * s) + 'px';
  }

  function pointerShim(source, touch) {
    var t = touch ? source.changedTouches[0] : source;
    return {
      preventDefault: function () { if (source.preventDefault) source.preventDefault(); },
      clientX: t.clientX,
      clientY: t.clientY,
      pointerId: touch ? t.identifier : 1
    };
  }

  window.addEventListener('resize', fit);
  window.addEventListener('keydown', onKey);
  if (window.PointerEvent) {
    cvs.addEventListener('pointerdown', onDown);
    cvs.addEventListener('pointermove', onMove);
    cvs.addEventListener('pointerup', onUp);
    cvs.addEventListener('pointercancel', onUp);
  } else {
    cvs.addEventListener('mousedown', function (e) { onDown(pointerShim(e, false)); });
    cvs.addEventListener('mousemove', function (e) { onMove(pointerShim(e, false)); });
    window.addEventListener('mouseup', function (e) { onUp(pointerShim(e, false)); });
    cvs.addEventListener('touchstart', function (e) { onDown(pointerShim(e, true)); }, { passive: false });
    cvs.addEventListener('touchmove', function (e) { onMove(pointerShim(e, true)); }, { passive: false });
    cvs.addEventListener('touchend', function (e) { onUp(pointerShim(e, true)); }, { passive: false });
    cvs.addEventListener('touchcancel', function (e) { onUp(pointerShim(e, true)); }, { passive: false });
  }
  cvs.addEventListener('wheel', onWheel, { passive: false });
  cvs.addEventListener('contextmenu', function (e) { e.preventDefault(); });

  (function applyQuery() {
    try {
      var q = new URLSearchParams(location.search);
      if (q.has('u')) { var u = parseFloat(q.get('u')); if (isFinite(u)) g.objX = g.lensX - u; }
      if (q.has('f')) { var f = parseFloat(q.get('f')); if (isFinite(f)) g.f = clamp(f, F_MIN, F_MAX); }
      if (q.has('screen')) { var sc = parseFloat(q.get('screen')); if (isFinite(sc)) g.screenX = clamp(sc, g.lensX + 2.0, 127.0); }
      if (q.get('src') === 'arrow') g.srcType = 1;
      if (q.get('preview') === '0') g.showPreview = false;
      if (q.get('normal') === '1') g.showNormal = true;
      if (q.get('rays') === '0') g.showRays = false;
      if (q.get('guides') === '0') g.showGuides = false;
    } catch (e) {}
    try {
      if (window.Android && typeof window.Android.isFullscreen === 'function')
        g.fullscreen = !!window.Android.isFullscreen();
    } catch (e) {}
  })();

  /* expose a little for debugging */
  window.__lens = { state: g, draw: draw };
  window.__setFullscreen = function (v) { g.fullscreen = !!v; schedule(); };

  (function setupParamModal() {
    var m = document.getElementById('paramModal');
    var ok = document.getElementById('paramApply');
    var cancel = document.getElementById('paramCancel');
    if (ok) ok.addEventListener('click', applyParamModal);
    if (cancel) cancel.addEventListener('click', closeParamModal);
    if (m) m.addEventListener('click', function (e) { if (e.target === m) closeParamModal(); });
  })();

  fit();
  draw();
})();
