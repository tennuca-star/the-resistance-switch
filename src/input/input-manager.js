export const ACTIONS = Object.freeze({
  UP: 'UP',
  DOWN: 'DOWN',
  LEFT: 'LEFT',
  RIGHT: 'RIGHT',
  CONFIRM: 'CONFIRM',
  BACK: 'BACK',
  ACTION_X: 'ACTION_X',
  HISTORY: 'HISTORY',
  PREV_TAB: 'PREV_TAB',
  NEXT_TAB: 'NEXT_TAB',
  ADVANCE: 'ADVANCE',
  RULES_PAUSE: 'RULES_PAUSE',
});

const DIRECTION_ACTIONS = [ACTIONS.UP, ACTIONS.DOWN, ACTIONS.LEFT, ACTIONS.RIGHT];

const KEY_TO_ACTION = {
  ArrowUp: ACTIONS.UP,
  KeyW: ACTIONS.UP,
  ArrowDown: ACTIONS.DOWN,
  KeyS: ACTIONS.DOWN,
  ArrowLeft: ACTIONS.LEFT,
  KeyA: ACTIONS.LEFT,
  ArrowRight: ACTIONS.RIGHT,
  KeyD: ACTIONS.RIGHT,
  Enter: ACTIONS.CONFIRM,
  Space: ACTIONS.CONFIRM,
  Backspace: ACTIONS.BACK,
  Escape: ACTIONS.BACK,
  KeyX: ACTIONS.ACTION_X,
  KeyY: ACTIONS.HISTORY,
  KeyH: ACTIONS.HISTORY,
  Tab: ACTIONS.HISTORY,
  KeyQ: ACTIONS.PREV_TAB,
  KeyE: ACTIONS.NEXT_TAB,
  ShiftLeft: ACTIONS.ADVANCE,
  ShiftRight: ACTIONS.ADVANCE,
  KeyF: ACTIONS.ADVANCE,
  KeyM: ACTIONS.RULES_PAUSE,
  KeyP: ACTIONS.RULES_PAUSE,
};

// Standard Web Gamepad indices mapped to Nintendo Switch physical face/shoulder buttons.
// On Switch (nx.js & standard position layout):
//   0 = B (bottom), 1 = A (right), 2 = Y (left), 3 = X (top)
//   4 = L / SL, 5 = R / SR, 6 = ZL, 7 = ZR
//   8 = Minus (-), 9 = Plus (+)
//   12 = D-Pad Up, 13 = D-Pad Down, 14 = D-Pad Left, 15 = D-Pad Right
const GAMEPAD_BUTTON_MAP = [
  [0, ACTIONS.BACK],
  [1, ACTIONS.CONFIRM],
  [2, ACTIONS.HISTORY],
  [3, ACTIONS.ACTION_X],
  [4, ACTIONS.PREV_TAB],
  [5, ACTIONS.NEXT_TAB],
  [6, ACTIONS.PREV_TAB],
  [7, ACTIONS.NEXT_TAB],
  [8, ACTIONS.RULES_PAUSE],
  [9, ACTIONS.ADVANCE],
  [10, ACTIONS.RULES_PAUSE],
  [11, ACTIONS.RULES_PAUSE],
  [12, ACTIONS.UP],
  [13, ACTIONS.DOWN],
  [14, ACTIONS.LEFT],
  [15, ACTIONS.RIGHT],
];

export const STICK_DEADZONE = 0.45;
export const REPEAT_DELAY = 0.30;
export const REPEAT_INTERVAL = 0.12;

export class InputManager {
  constructor() {
    this._keysDown = new Set();
    this._prevHeld = new Set();
    this._prevPerPadHeld = new Map();
    this._repeatTimers = new Map();
    this._confirmHoldSeconds = 0;
    this._confirmHoldLockedUntilRelease = false;
  }

  setKeyState(code, isDown) {
    if (isDown) {
      this._keysDown.add(code);
    } else {
      this._keysDown.delete(code);
    }
  }

  clearKeys() {
    this._keysDown.clear();
  }

  resetConfirmHold() {
    this._confirmHoldSeconds = 0;
    this._confirmHoldLockedUntilRelease = true;
  }

  _collectPadActions(pad) {
    const held = new Set();
    if (!pad) return held;
    const buttons = pad.buttons || [];
    for (const [idx, action] of GAMEPAD_BUTTON_MAP) {
      if (buttons[idx] && buttons[idx].pressed) {
        held.add(action);
      }
    }
    const axes = pad.axes || [];
    const ax = Number(axes[0] || 0);
    const ay = Number(axes[1] || 0);
    if (ax < -STICK_DEADZONE) held.add(ACTIONS.LEFT);
    if (ax > STICK_DEADZONE) held.add(ACTIONS.RIGHT);
    if (ay < -STICK_DEADZONE) held.add(ACTIONS.UP);
    if (ay > STICK_DEADZONE) held.add(ACTIONS.DOWN);
    return held;
  }

  _collectHeldActions(gamepads) {
    const held = new Set();

    for (const code of this._keysDown) {
      const action = KEY_TO_ACTION[code];
      if (action) held.add(action);
    }

    const perPadHeld = [];
    if (Array.isArray(gamepads)) {
      gamepads.forEach((pad, idx) => {
        // Slot vazio (null) fica null: quem conta controles conectados
        // não pode confundir slot vazio com controle presente.
        if (!pad) {
          perPadHeld[idx] = null;
          return;
        }
        const padActions = this._collectPadActions(pad);
        perPadHeld[idx] = padActions;
        for (const a of padActions) held.add(a);
      });
    }

    return { held, perPadHeld };
  }

  update(dt, gamepads = []) {
    const clampedDt = Math.min(Math.max(dt || 0, 0), 0.5);
    const { held, perPadHeld } = this._collectHeldActions(gamepads);
    const pressed = new Set();
    const perPadPressed = [];

    perPadHeld.forEach((padSet, idx) => {
      if (!padSet) {
        perPadPressed[idx] = null;
        this._prevPerPadHeld.delete(idx);
        return;
      }
      const prevSet = this._prevPerPadHeld.get(idx) || new Set();
      const padEdge = new Set();
      for (const a of padSet) {
        if (!prevSet.has(a)) padEdge.add(a);
      }
      perPadPressed[idx] = padEdge;
      this._prevPerPadHeld.set(idx, padSet);
    });

    for (const action of held) {
      if (!this._prevHeld.has(action)) {
        pressed.add(action);
        if (DIRECTION_ACTIONS.includes(action)) {
          this._repeatTimers.set(action, REPEAT_DELAY);
        }
      } else if (DIRECTION_ACTIONS.includes(action)) {
        const remaining = (this._repeatTimers.get(action) ?? REPEAT_DELAY) - clampedDt;
        if (remaining <= 0) {
          pressed.add(action);
          this._repeatTimers.set(action, REPEAT_INTERVAL);
        } else {
          this._repeatTimers.set(action, remaining);
        }
      }
    }

    for (const action of DIRECTION_ACTIONS) {
      if (!held.has(action)) {
        this._repeatTimers.delete(action);
      }
    }

    if (held.has(ACTIONS.CONFIRM)) {
      if (!this._confirmHoldLockedUntilRelease) {
        this._confirmHoldSeconds += clampedDt;
      }
    } else {
      this._confirmHoldSeconds = 0;
      this._confirmHoldLockedUntilRelease = false;
    }

    this._prevHeld = held;

    return {
      pressed,
      held,
      perPadPressed,
      confirmHoldSeconds: this._confirmHoldSeconds,
    };
  }
}
