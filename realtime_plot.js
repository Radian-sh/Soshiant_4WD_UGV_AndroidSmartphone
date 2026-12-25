class Realtime3AxisPlot {
  constructor(canvasId, unitLabel, maxSamples = 120) {
    this.canvas = document.getElementById(canvasId);
    this.ctx = this.canvas.getContext("2d");
    this.unitLabel = unitLabel;
    this.maxSamples = maxSamples;
    this.series = [[], [], []];
    this.colors = ["#f85149", "#3fb950", "#58a6ff"];
  }

  push(v0, v1, v2) {
    const vals = [v0, v1, v2];
    for (let i = 0; i < 3; i++) {
      this.series[i].push(vals[i]);
      if (this.series[i].length > this.maxSamples) {
        this.series[i].shift();
      }
    }
    this.render();
  }

  render() {
    const ctx = this.ctx;
    const w = this.canvas.width;
    const h = this.canvas.height;
    const padL = 48, padR = 12, padT = 14, padB = 18;
    const plotW = w - padL - padR;
    const plotH = h - padT - padB;

    ctx.clearRect(0, 0, w, h);

    let minV = -1.0, maxV = 1.0;
    for (let c = 0; c < 3; c++) {
      for (const v of this.series[c]) {
        if (v < minV) minV = v;
        if (v > maxV) maxV = v;
      }
    }
    const margin = Math.max(0.2, (maxV - minV) * 0.12);
    minV -= margin;
    maxV += margin;
    const span = maxV - minV || 1.0;

    ctx.strokeStyle = "#21262d";
    ctx.fillStyle = "#8b949e";
    ctx.font = "11px monospace";
    ctx.lineWidth = 1;
    const steps = 4;
    for (let i = 0; i <= steps; i++) {
      const y = padT + (plotH * i) / steps;
      const val = maxV - (span * i) / steps;
      ctx.beginPath();
      ctx.moveTo(padL, y);
      ctx.lineTo(w - padR, y);
      ctx.stroke();
      ctx.fillText(val.toFixed(1), 4, y + 4);
    }

    for (let c = 0; c < 3; c++) {
      const pts = this.series[c];
      if (pts.length < 2) continue;
      ctx.strokeStyle = this.colors[c];
      ctx.lineWidth = 2;
      ctx.beginPath();
      for (let i = 0; i < pts.length; i++) {
        const x = padL + (plotW * i) / (this.maxSamples - 1);
        const y = padT + plotH * (1 - (pts[i] - minV) / span);
        if (i === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      }
      ctx.stroke();
    }
  }
}
