import { ResistanceApp } from '../app.js';

const STORAGE_KEY = 'the_resistance_switch_oled_v1';

export function bootBrowserGame({ canvas, embeddedSprites = null, onStatusUpdate = null } = {}) {
  const ctx = canvas.getContext('2d');
  let dockedSim = false;

  const platform = {
    isDocked: () => dockedSim || Boolean(document.fullscreenElement),
    loadStorage: () => {
      try {
        const raw = localStorage.getItem(STORAGE_KEY);
        return raw ? JSON.parse(raw) : null;
      } catch {
        return null;
      }
    },
    saveStorage: (data) => {
      try {
        localStorage.setItem(STORAGE_KEY, JSON.stringify(data));
      } catch {
        // Ignore private browsing storage restrictions.
      }
    },
    writeBinary: null,
    spriteBaseUrl: embeddedSprites ? '' : './assets/sprites',
    embeddedSprites,
  };

  const app = new ResistanceApp({ platform });
  app.init();

  const onKeyDown = (e) => {
    if (app.ui.keyboard.open) {
      if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight'].includes(e.code)) {
        e.preventDefault();
        app.input.setKeyState(e.code, true);
        return;
      }
      if (app.handlePhysicalTextKey(e.key)) {
        e.preventDefault();
        return;
      }
    }
    if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', 'Space', 'Tab'].includes(e.code)) {
      e.preventDefault();
    }
    app.input.setKeyState(e.code, true);
  };

  const onKeyUp = (e) => {
    app.input.setKeyState(e.code, false);
  };

  const onBlur = () => {
    app.input.clearKeys();
  };

  window.addEventListener('keydown', onKeyDown);
  window.addEventListener('keyup', onKeyUp);
  window.addEventListener('blur', onBlur);

  const onPointerDown = (e) => {
    const rect = canvas.getBoundingClientRect();
    const cx = ((e.clientX - rect.left) / rect.width) * canvas.width;
    const cy = ((e.clientY - rect.top) / rect.height) * canvas.height;
    app.handlePointerTap(cx, cy);
  };
  canvas.addEventListener('pointerdown', onPointerDown);

  let lastTs = performance.now();
  let fpsCounter = 0;
  let fpsTimer = 0;
  let currentFps = 60;

  function frame(now) {
    const dt = (now - lastTs) / 1000;
    lastTs = now;
    fpsCounter++;
    fpsTimer += dt;
    if (fpsTimer >= 0.5) {
      currentFps = Math.round(fpsCounter / fpsTimer);
      fpsCounter = 0;
      fpsTimer = 0;
      if (onStatusUpdate) {
        const pads = navigator.getGamepads ? Array.from(navigator.getGamepads()).filter(Boolean) : [];
        onStatusUpdate({ fps: currentFps, docked: platform.isDocked(), gamepadCount: pads.length });
      }
    }

    const pads = navigator.getGamepads ? Array.from(navigator.getGamepads()) : [];
    app.update(dt, pads);
    app.render(ctx);
    requestAnimationFrame(frame);
  }

  requestAnimationFrame(frame);

  return {
    app,
    setDockedSim(flag) {
      dockedSim = Boolean(flag);
    },
    triggerVirtualButton(code, isDown) {
      app.input.setKeyState(code, isDown);
    },
  };
}
