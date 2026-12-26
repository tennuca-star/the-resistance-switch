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
    this.ambientDots = Array.from({ length: 24 }, (_, i) => ({
      x: ((i * 197) % 1280),
      y: ((i * 131) % 720),
      r: 1.5 + (i % 3),
      speed: 8 + (i % 5) * 4,
      color: i % 2 === 0 ? 'rgba(14, 165, 233, 0.16)' : 'rgba(239, 68, 68, 0.14)',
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

  triggerShake(intensity = 10, duration = 0.28) {
    this.shakeIntensity = intensity;
    this.shakeDuration = Math.max(0.05, duration);
    this.shakeTimer = this.shakeDuration;
  }

  getShakeOffset() {
    if (this.shakeTimer <= 0) return { x: 0, y: 0 };
    const ratio = this.shakeTimer / this.shakeDuration;
    const amp = this.shakeIntensity * ratio;
    return {
      x: Math.sin(this.time * 75) * amp,
      y: Math.cos(this.time * 63) * amp * 0.7,
    };
  }

  spawnVictoryBurst(primaryColor = '#0EA5E9') {
    const palette = [primaryColor, '#FACC15', '#F9FAFB', '#22C55E'];
    for (let i = 0; i < 60; i++) {
      const angle = (Math.PI * 2 * i) / 60 + (i % 5) * 0.07;
      const speed = 150 + (i % 7) * 55;
      this.particles.push({
        x: 640 + ((i % 9) - 4) * 28,
        y: 260 + ((i % 5) - 2) * 18,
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
