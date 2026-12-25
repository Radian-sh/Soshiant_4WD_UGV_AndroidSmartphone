class CircularJoystick {
  constructor(canvas, onChange) {
    this.canvas = canvas;
    this.ctx = canvas.getContext("2d");
    this.onChange = onChange;

    this.radius = canvas.width / 2;
    this.maxKnobTravel = this.radius - 32;
    this.knobX = 0;
    this.knobY = 0;
    this.dragging = false;
    this.enabled = true;

    this.bindEvents();
    this.draw();
  }

  setEnabled(flag) {
    this.enabled = flag;
    if (!flag) {
      this.knobX = 0;
      this.knobY = 0;
      this.dragging = false;
    }
    this.draw();
  }

  bindEvents() {
    const start = (e) => {
      if (!this.enabled) return;
      this.dragging = true;
      this.updateFromEvent(e);
    };
    const move = (e) => {
      if (!this.dragging || !this.enabled) return;
      e.preventDefault();
      this.updateFromEvent(e);
    };
    const end = () => {
      if (!this.dragging) return;
      this.dragging = false;
      this.knobX = 0;
      this.knobY = 0;
      this.draw();
      this.onChange(0, 0);
    };

    this.canvas.addEventListener("mousedown", start);
    window.addEventListener("mousemove", move);
    window.addEventListener("mouseup", end);

    this.canvas.addEventListener("touchstart", start, { passive: false });
    window.addEventListener("touchmove", move, { passive: false });
    window.addEventListener("touchend", end);
  }

  updateFromEvent(e) {
    const rect = this.canvas.getBoundingClientRect();
    const clientX = e.touches ? e.touches[0].clientX : e.clientX;
    const clientY = e.touches ? e.touches[0].clientY : e.clientY;

    let dx = clientX - rect.left - this.radius;
    let dy = clientY - rect.top - this.radius;
    const dist = Math.hypot(dx, dy);
    if (dist > this.maxKnobTravel) {
      dx = (dx / dist) * this.maxKnobTravel;
      dy = (dy / dist) * this.maxKnobTravel;
    }
    this.knobX = dx;
    this.knobY = dy;
    this.draw();

    const steering = +(dx / this.maxKnobTravel).toFixed(3);
    const throttle = +(-dy / this.maxKnobTravel).toFixed(3);
    this.onChange(throttle, steering);
  }

  draw() {
    const ctx = this.ctx;
    const r = this.radius;
    ctx.clearRect(0, 0, this.canvas.width, this.canvas.height);

    ctx.strokeStyle = "#30363d";
    ctx.lineWidth = 2;
    ctx.beginPath();
    ctx.arc(r, r, r - 6, 0, Math.PI * 2);
    ctx.stroke();

    ctx.beginPath();
    ctx.arc(r, r, this.maxKnobTravel * 0.5, 0, Math.PI * 2);
    ctx.stroke();

    ctx.beginPath();
    ctx.moveTo(r, 12); ctx.lineTo(r, this.canvas.height - 12);
    ctx.moveTo(12, r); ctx.lineTo(this.canvas.width - 12, r);
    ctx.stroke();

    ctx.fillStyle = this.enabled ? "#2f81f7" : "#484f58";
    ctx.beginPath();
    ctx.arc(r + this.knobX, r + this.knobY, 26, 0, Math.PI * 2);
    ctx.fill();
    ctx.strokeStyle = "#e6edf3";
    ctx.lineWidth = 2;
    ctx.stroke();
  }
}

class ControlPageController {
  constructor() {
    this.mode = 0;
    this.throttle = 0;
    this.steering = 0;
    this.lastSendMs = 0;

    this.manualBtn = document.getElementById("manualModeBtn");
    this.autoBtn = document.getElementById("autoModeBtn");
    this.estopBtn = document.getElementById("estopBtn");
    this.modeBox = document.getElementById("activeModeBox");
    this.throttleBox = document.getElementById("throttleBox");
    this.steeringBox = document.getElementById("steeringBox");
    this.hint = document.getElementById("joystickHint");

    this.joystick = new CircularJoystick(
      document.getElementById("joystickCanvas"),
      (thr, str) => this.onJoystickMove(thr, str)
    );

    this.manualBtn.addEventListener("click", () => this.setMode(0));
    this.autoBtn.addEventListener("click", () => this.setMode(1));
    this.estopBtn.addEventListener("click", () => this.triggerEstop());
  }

  setMode(newMode) {
    this.mode = newMode;
    const isManual = (newMode === 0);
    this.joystick.setEnabled(isManual);
    this.modeBox.value = isManual ? "MANUAL" : "AUTO (RL DDPG)";
    this.manualBtn.className = isManual ? "btn-active" : "btn-secondary";
    this.autoBtn.className = isManual ? "btn-secondary" : "btn-active";
    this.hint.textContent = isManual
      ? "Drag the circular joystick to steer & drive in Manual Mode."
      : "Automatic RL DDPG Controller active on PC. Joystick locked.";
    this.sendCommand(0, 0, 0);
  }

  onJoystickMove(throttle, steering) {
    this.throttle = throttle;
    this.steering = steering;
    this.throttleBox.value = throttle.toFixed(2);
    this.steeringBox.value = steering.toFixed(2);
    const now = performance.now();
    if (now - this.lastSendMs > 40 || (throttle === 0 && steering === 0)) {
      this.lastSendMs = now;
      this.sendCommand(throttle, steering, 0);
    }
  }

  triggerEstop() {
    this.throttle = 0;
    this.steering = 0;
    this.throttleBox.value = "0.00";
    this.steeringBox.value = "0.00";
    this.sendCommand(0, 0, 1);
  }

  async sendCommand(throttle, steering, estop) {
    try {
      await fetch("/api/control", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          mode: this.mode,
          throttle,
          steering,
          estop,
        }),
      });
    } catch (e) {
      console.warn("Control command failed:", e);
    }
  }
}

window.addEventListener("DOMContentLoaded", () => new ControlPageController());
