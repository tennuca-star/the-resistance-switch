export function easeOutCubic(t) {
  const c = Math.max(0, Math.min(1, t));
  return 1 - Math.pow(1 - c, 3);
}

export function easeOutBack(t) {
  const c = Math.max(0, Math.min(1, t));
  const c1 = 1.70158;
  const c3 = c1 + 1;
  return 1 + c3 * Math.pow(c - 1, 3) + c1 * Math.pow(c - 1, 2);
}

export class Animator {
  constructor() {
    this.time = 0;
    this.shakeTimer = 0;
    this.shakeDuration = 0.001;
    this.shakeIntensity = 0;
    this.particles = [];
    this.rings = [];
    this.focusSpring = { active: false, x: 0, y: 0, w: 0, h: 0 };
    this._shakeOffset = { x: 0, y: 0 };
    this.ambientDots = Array.from({ length: 20 }, (_, i) => ({
      x: ((i * 211) % 1280),
      y: ((i * 137) % 720),
      r: 1.4 + (i % 3) * 0.8,
      speed: 7 + (i % 5) * 3.5,
      color: i % 2 === 0 ? 'rgba(14, 165, 233, 0.14)' : 'rgba(239, 68, 68, 0.12)',
    }));
  }

  update(dt) {
    const step = Math.min(Math.max(dt || 0, 0), 0.05);
    this.time += step;

    if (this.shakeTimer > 0) {
      this.shakeTimer = Math.max(0, this.shakeTimer - step);
    }

    for (const d of this.ambientDots) {
      d.y -= d.speed * step;
      if (d.y < -10) d.y = 730;
    }

    for (let i = this.rings.length - 1; i >= 0; i--) {
      const ring = this.rings[i];
      ring.age += step;
      if (ring.age >= ring.duration) {
        this.rings.splice(i, 1);
      }
    }

    for (let i = this.particles.length - 1; i >= 0; i--) {
      const p = this.particles[i];
      p.life -= step;
      if (p.life <= 0) {
        this.particles.splice(i, 1);
        continue;
      }
      p.x += p.vx * step;
      p.y += p.vy * step;
      p.vy += 260 * step;
      p.rot += p.vrot * step;
    }
  }

  trackFocusRect(targetRect, dt = 0.016) {
    if (!targetRect) {
      this.focusSpring.active = false;
      return null;
    }
    if (!this.focusSpring.active) {
      this.focusSpring = { active: true, x: targetRect.x, y: targetRect.y, w: targetRect.w, h: targetRect.h };
      return this.focusSpring;
    }
    const alpha = 1 - Math.exp(-20 * Math.min(dt, 0.05));
    this.focusSpring.x += (targetRect.x - this.focusSpring.x) * alpha;
    this.focusSpring.y += (targetRect.y - this.focusSpring.y) * alpha;
    this.focusSpring.w += (targetRect.w - this.focusSpring.w) * alpha;
    this.focusSpring.h += (targetRect.h - this.focusSpring.h) * alpha;
    return this.focusSpring;
  }

  spawnPulseRing(x, y, color = '#FACC15', maxRadius = 110, duration = 0.45) {
    this.rings.push({ x, y, color, maxRadius, duration, age: 0 });
  }

  triggerShake(intensity = 10, duration = 0.28) {
    this.shakeIntensity = intensity;
    this.shakeDuration = Math.max(0.05, duration);
    this.shakeTimer = this.shakeDuration;
  }

  getShakeOffset() {
    // Objeto reutilizado (lido na hora por quem chama): zero alocação/frame.
    if (this.shakeTimer <= 0) {
      this._shakeOffset.x = 0;
      this._shakeOffset.y = 0;
      return this._shakeOffset;
    }
    const ratio = this.shakeTimer / this.shakeDuration;
    const amp = this.shakeIntensity * ratio;
    this._shakeOffset.x = Math.sin(this.time * 75) * amp;
    this._shakeOffset.y = Math.cos(this.time * 63) * amp * 0.7;
    return this._shakeOffset;
  }

  spawnVictoryBurst(primaryColor = '#0EA5E9') {
    const palette = [primaryColor, '#FACC15', '#F9FAFB', '#22C55E'];
    for (let i = 0; i < 64; i++) {
      const angle = (Math.PI * 2 * i) / 64 + (i % 5) * 0.07;
      const speed = 150 + (i % 7) * 55;
      this.particles.push({
        x: 640 + ((i % 9) - 4) * 28,
        y: 250 + ((i % 5) - 2) * 18,
        vx: Math.cos(angle) * speed,
        vy: Math.sin(angle) * speed - 130,
        size: 5 + (i % 6),
        color: palette[i % palette.length],
        life: 1.6 + (i % 4) * 0.35,
        maxLife: 2.4,
        rot: i * 0.4,
        vrot: (i % 2 === 0 ? 1 : -1) * 5,
      });
    }
  }

  renderParticles(ctx) {
    // Anéis não mexem na transform: sem save/restore por anel, só
    // restaura o globalAlpha no fim.
    for (const ring of this.rings) {
      const t = easeOutCubic(ring.age / ring.duration);
      ctx.globalAlpha = Math.max(0, (1 - t) * 0.65);
      ctx.strokeStyle = ring.color;
      ctx.lineWidth = Math.max(1.5, 5 * (1 - t));
      ctx.beginPath();
      ctx.arc(ring.x, ring.y, 18 + ring.maxRadius * t, 0, Math.PI * 2);
      ctx.stroke();
    }
    if (this.rings.length > 0) ctx.globalAlpha = 1;

    for (const p of this.particles) {
      ctx.save();
      ctx.globalAlpha = Math.max(0, Math.min(1, p.life / 0.8));
      ctx.translate(p.x, p.y);
      ctx.rotate(p.rot);
      ctx.fillStyle = p.color;
      ctx.fillRect(-p.size / 2, -p.size / 2, p.size, p.size * 0.65);
      ctx.restore();
    }
  }
}
