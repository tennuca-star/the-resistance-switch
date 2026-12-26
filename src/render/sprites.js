export const SPRITE_KEYS = Object.freeze([
  'resistance_shield',
  'spy_mask',
  'commander_star',
  'bodyguard_shield',
  'false_commander',
  'assassin_crosshair',
  'deep_cover',
  'blind_spy',
  'leader_crown',
  'card_success',
  'card_sabotage',
  'skull_alert',
]);

export class SpriteBank {
  constructor() {
    this._images = new Map();
    this._loading = new Set();
    this._vectorOnly = false;
    this.stats = { imageDraws: 0, vectorDraws: 0 };
  }

  loadedCount() {
    return this._images.size;
  }

  // Modo de emergência de memória (v1.1.2): só desenho vetorial, sem
  // drawImage de PNG, para não alocar superfícies nativas novas.
  setVectorOnly(enabled) {
    this._vectorOnly = !!enabled;
  }

  loadAll(baseUrl = '', dataUrlMap = null) {
    if (typeof globalThis.Image === 'undefined') return;
    const queue = [];
    for (const key of SPRITE_KEYS) {
      if (this._images.has(key) || this._loading.has(key)) continue;
      const src = dataUrlMap && dataUrlMap[key]
        ? dataUrlMap[key]
        : baseUrl
          ? `${baseUrl.replace(/\/$/, '')}/${key}.png`
          : null;
      if (!src) continue;
      queue.push({ key, src });
    }

    // Escalonado: no máximo 2 decodes por vez (disparar os 12 de uma vez
    // engasga o boot no Switch). Cada onload/onerror libera o próximo;
    // o fallback vetorial cobre os sprites que ainda não chegaram.
    const MAX_PARALLEL_LOADS = 2;
    let inFlight = 0;
    const pump = () => {
      while (inFlight < MAX_PARALLEL_LOADS && queue.length > 0) {
        const { key, src } = queue.shift();
        this._loading.add(key);
        inFlight++;
        let settled = false;
        let timer = null;
        const settle = () => {
          if (settled) return;
          settled = true;
          if (timer !== null && typeof clearTimeout === 'function') clearTimeout(timer);
          this._loading.delete(key);
          inFlight--;
          pump();
        };
        try {
          const img = new globalThis.Image();
          img.onload = () => {
            this._images.set(key, img);
            settle();
          };
          img.onerror = () => {
            // Vector fallback stays active seamlessly.
            settle();
          };
          // Se um decode travar sem onload/onerror, não segura a fila:
          // libera a vaga (a imagem ainda pode chegar depois via onload).
          if (typeof setTimeout === 'function') {
            timer = setTimeout(settle, 4000);
          }
          img.src = src;
        } catch {
          settle();
        }
      }
    };
    pump();
  }

  draw(ctx, key, x, y, size) {
    // Coordenadas/tamanho inteiros: evita resampling fracionário a cada
    // frame (ex.: sprites com "bob" senoidal na tela de título).
    const ix = Math.round(x);
    const iy = Math.round(y);
    const isize = Math.max(1, Math.round(size));
    const img = this._images.get(key);
    if (!this._vectorOnly && img && img.width > 0) {
      this.stats.imageDraws++;
      ctx.drawImage(img, ix, iy, isize, isize);
      return;
    }
    this.stats.vectorDraws++;
    this._drawVectorFallback(ctx, key, ix + isize / 2, iy + isize / 2, isize * 0.44);
  }

  _drawVectorFallback(ctx, key, cx, cy, r) {
    ctx.save();
    ctx.translate(cx, cy);
    ctx.lineJoin = 'round';
    ctx.lineCap = 'round';

    const drawShield = (fill, stroke) => {
      ctx.beginPath();
      ctx.moveTo(0, -r);
      ctx.lineTo(r * 0.88, -r * 0.66);
      ctx.lineTo(r * 0.80, r * 0.24);
      ctx.lineTo(0, r);
      ctx.lineTo(-r * 0.80, r * 0.24);
      ctx.lineTo(-r * 0.88, -r * 0.66);
      ctx.closePath();
      ctx.fillStyle = fill;
      ctx.fill();
      ctx.lineWidth = Math.max(2, r * 0.12);
      ctx.strokeStyle = stroke;
      ctx.stroke();
    };

    const drawStar = (outer, inner, fill, stroke) => {
      ctx.beginPath();
      for (let i = 0; i < 10; i++) {
        const ang = -Math.PI / 2 + (i * Math.PI) / 5;
        const rad = i % 2 === 0 ? outer : inner;
        const px = Math.cos(ang) * rad;
        const py = Math.sin(ang) * rad;
        if (i === 0) ctx.moveTo(px, py);
        else ctx.lineTo(px, py);
      }
      ctx.closePath();
      ctx.fillStyle = fill;
      ctx.fill();
      ctx.lineWidth = Math.max(1.5, r * 0.08);
      ctx.strokeStyle = stroke;
      ctx.stroke();
    };

    const drawCircleBadge = (fill, stroke) => {
      ctx.beginPath();
      ctx.arc(0, 0, r, 0, Math.PI * 2);
      ctx.fillStyle = fill;
      ctx.fill();
      ctx.lineWidth = Math.max(2, r * 0.12);
      ctx.strokeStyle = stroke;
      ctx.stroke();
    };

    if (key === 'resistance_shield' || key === 'card_success') {
      drawShield('#0B3B5E', '#0EA5E9');
      ctx.beginPath();
      ctx.moveTo(-r * 0.38, 0);
      ctx.lineTo(-r * 0.08, r * 0.34);
      ctx.lineTo(r * 0.44, -r * 0.30);
      ctx.strokeStyle = '#F9FAFB';
      ctx.lineWidth = Math.max(2.5, r * 0.16);
      ctx.stroke();
    } else if (key === 'spy_mask' || key === 'card_sabotage') {
      drawCircleBadge('#3B0D14', '#EF4444');
      ctx.beginPath();
      ctx.moveTo(-r * 0.45, -r * 0.45);
      ctx.lineTo(r * 0.45, r * 0.45);
      ctx.moveTo(r * 0.45, -r * 0.45);
      ctx.lineTo(-r * 0.45, r * 0.45);
      ctx.strokeStyle = '#F9FAFB';
      ctx.lineWidth = Math.max(2.5, r * 0.16);
      ctx.stroke();
    } else if (key === 'commander_star') {
      drawCircleBadge('#0C2F4D', '#38BDF8');
      drawStar(r * 0.65, r * 0.28, '#38BDF8', '#F9FAFB');
    } else if (key === 'bodyguard_shield') {
      drawShield('#0A3B3A', '#14B8A6');
      ctx.fillStyle = '#F9FAFB';
      ctx.fillRect(-r * 0.14, -r * 0.45, r * 0.28, r * 0.90);
      ctx.fillRect(-r * 0.45, -r * 0.14, r * 0.90, r * 0.28);
    } else if (key === 'false_commander') {
      drawCircleBadge('#2E104E', '#A855F7');
      drawStar(r * 0.62, r * 0.26, '#A855F7', '#F43F5E');
      ctx.beginPath();
      ctx.moveTo(-r * 0.6, r * 0.6);
      ctx.lineTo(r * 0.6, -r * 0.6);
      ctx.strokeStyle = '#EF4444';
      ctx.lineWidth = Math.max(2.5, r * 0.14);
      ctx.stroke();
    } else if (key === 'assassin_crosshair') {
      drawCircleBadge('#380B18', '#F43F5E');
      ctx.beginPath();
      ctx.arc(0, 0, r * 0.55, 0, Math.PI * 2);
      ctx.strokeStyle = '#F9FAFB';
      ctx.lineWidth = Math.max(2, r * 0.08);
      ctx.stroke();
      ctx.beginPath();
      ctx.moveTo(0, -r * 0.9);
      ctx.lineTo(0, r * 0.9);
      ctx.moveTo(-r * 0.9, 0);
      ctx.lineTo(r * 0.9, 0);
      ctx.strokeStyle = '#F43F5E';
      ctx.lineWidth = Math.max(2, r * 0.10);
      ctx.stroke();
    } else if (key === 'deep_cover') {
      drawCircleBadge('#3B1C08', '#F97316');
      ctx.beginPath();
      ctx.moveTo(0, -r * 0.55);
      ctx.lineTo(r * 0.52, r * 0.48);
      ctx.lineTo(-r * 0.52, r * 0.48);
      ctx.closePath();
      ctx.fillStyle = '#111827';
      ctx.fill();
      ctx.strokeStyle = '#F97316';
      ctx.lineWidth = Math.max(2, r * 0.10);
      ctx.stroke();
    } else if (key === 'blind_spy') {
      drawCircleBadge('#3D0C26', '#EC4899');
      ctx.fillStyle = '#F9FAFB';
      ctx.fillRect(-r * 0.68, -r * 0.18, r * 1.36, r * 0.36);
    } else if (key === 'leader_crown') {
      ctx.beginPath();
      ctx.moveTo(-r * 0.78, r * 0.58);
      ctx.lineTo(-r * 0.86, -r * 0.40);
      ctx.lineTo(-r * 0.35, r * 0.05);
      ctx.lineTo(0, -r * 0.66);
      ctx.lineTo(r * 0.35, r * 0.05);
      ctx.lineTo(r * 0.86, -r * 0.40);
      ctx.lineTo(r * 0.78, r * 0.58);
      ctx.closePath();
      ctx.fillStyle = '#FACC15';
      ctx.fill();
      ctx.strokeStyle = '#FEF08A';
      ctx.lineWidth = Math.max(2, r * 0.08);
      ctx.stroke();
    } else {
      // skull_alert
      ctx.beginPath();
      ctx.moveTo(0, -r * 0.85);
      ctx.lineTo(r * 0.88, r * 0.75);
      ctx.lineTo(-r * 0.88, r * 0.75);
      ctx.closePath();
      ctx.fillStyle = '#450A0A';
      ctx.fill();
      ctx.strokeStyle = '#EF4444';
      ctx.lineWidth = Math.max(2, r * 0.12);
      ctx.stroke();
      ctx.fillStyle = '#FACC15';
      ctx.fillRect(-r * 0.1, -r * 0.28, r * 0.2, r * 0.55);
      ctx.fillRect(-r * 0.1, r * 0.40, r * 0.2, r * 0.18);
    }

    ctx.restore();
  }
}
