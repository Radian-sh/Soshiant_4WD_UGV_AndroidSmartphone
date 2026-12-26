class TelemetryPageController {
  constructor() {
    this.accelPlot = new Realtime3AxisPlot("accelPlot", "m/s²");
    this.magPlot = new Realtime3AxisPlot("magPlot", "µT");
    this.gyroPlot = new Realtime3AxisPlot("gyroPlot", "rad/s");
    this.pollIntervalMs = 80;
    this.pollLoop();
  }

  async pollLoop() {
    try {
      const res = await fetch("/api/telemetry");
      const d = await res.json();

      this.accelPlot.push(d.accel.x, d.accel.y, d.accel.z);
      document.getElementById("axVal").textContent = d.accel.x.toFixed(2);
      document.getElementById("ayVal").textContent = d.accel.y.toFixed(2);
      document.getElementById("azVal").textContent = d.accel.z.toFixed(2);

      this.magPlot.push(d.mag.x, d.mag.y, d.mag.z);
      document.getElementById("mxVal").textContent = d.mag.x.toFixed(2);
      document.getElementById("myVal").textContent = d.mag.y.toFixed(2);
      document.getElementById("mzVal").textContent = d.mag.z.toFixed(2);

      this.gyroPlot.push(d.gyro.pitch, d.gyro.roll, d.gyro.yaw);
      document.getElementById("gpVal").textContent = d.gyro.pitch.toFixed(3);
      document.getElementById("grVal").textContent = d.gyro.roll.toFixed(3);
      document.getElementById("gyVal").textContent = d.gyro.yaw.toFixed(3);

      document.getElementById("batSoc").textContent = d.battery.soc_percent.toFixed(1);
      document.getElementById("batVolt").textContent = d.battery.voltage_mv.toFixed(0);
      document.getElementById("batTemp").textContent = d.battery.temperature_c.toFixed(1);

      document.getElementById("gpsLatLon").textContent =
        `${d.gps.lat.toFixed(6)}, ${d.gps.lon.toFixed(6)}`;
      document.getElementById("gpsAlt").textContent = `${d.gps.alt.toFixed(1)} m`;
      document.getElementById("activeTs").textContent = `${d.sampling_time_ms} ms`;

      this.pollIntervalMs = Math.max(40, Math.min(250, d.sampling_time_ms || 80));
    } catch (e) {
      console.warn("Telemetry poll error:", e);
    }
    setTimeout(() => this.pollLoop(), this.pollIntervalMs);
  }
}

window.addEventListener("DOMContentLoaded", () => new TelemetryPageController());
