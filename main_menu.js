class MainMenuController {
  constructor() {
    this.pingClient = new PingClient("");
    this.origin = window.location.origin;

    this.samplingInput = document.getElementById("samplingTimeInput");
    this.applyBtn = document.getElementById("applySamplingBtn");
    this.samplingStatus = document.getElementById("samplingStatus");
    this.rxPingBox = document.getElementById("rxPingBox");
    this.txPingBox = document.getElementById("txPingBox");
    this.originBadge = document.getElementById("serverOriginBadge");
    this.controlLinkText = document.getElementById("controlLinkText");
    this.telemetryLinkText = document.getElementById("telemetryLinkText");
    this.endpointsBody = document.getElementById("pythonEndpointsBody");

    this.init();
  }

  async init() {
    this.originBadge.textContent = `Server: ${this.origin}`;
    this.controlLinkText.textContent = `${this.origin}/control`;
    this.telemetryLinkText.textContent = `${this.origin}/telemetry`;

    const endpoints = [
      ["Filtered IMU / GPS / Battery JSON", `${this.origin}/api/telemetry`, "JSON"],
      ["Low-Latency Binary Telemetry", `${this.origin}/api/telemetry/binary`, "Packed C Struct"],
      ["Front Camera Stream (OpenCV)", `${this.origin}/stream/front`, "MJPEG"],
      ["Back Camera Stream (OpenCV)", `${this.origin}/stream/back`, "MJPEG"],
      ["Control Command Input (DDPG)", `${this.origin}/api/control`, "POST JSON"],
    ];
    this.endpointsBody.innerHTML = endpoints
      .map(([name, url, fmt]) => `<tr><td>${name}</td><td><code>${url}</code></td><td>${fmt}</td></tr>`)
      .join("");

    this.applyBtn.addEventListener("click", () => this.applySamplingTime());
    await this.loadInitialSamplingTime();

    setInterval(() => this.refreshPing(), 500);
  }

  async loadInitialSamplingTime() {
    try {
      const res = await fetch("/api/telemetry");
      const data = await res.json();
      if (data.sampling_time_ms) {
        this.samplingInput.value = data.sampling_time_ms;
      }
    } catch (e) {
      console.warn("Initial telemetry load failed:", e);
    }
  }

  async applySamplingTime() {
    const val = parseInt(this.samplingInput.value, 10);
    if (isNaN(val) || val < 5 || val > 5000) {
      this.samplingStatus.style.color = "#f85149";
      this.samplingStatus.textContent = "Enter Ts between 5 and 5000 ms.";
      return;
    }
    try {
      const res = await fetch("/api/config/sampling", {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ sampling_time_ms: val }),
      });
      const data = await res.json();
      if (data.ok) {
        this.samplingInput.value = data.sampling_time_ms;
        this.samplingStatus.style.color = "#3fb950";
        this.samplingStatus.textContent = `Applied Ts = ${data.sampling_time_ms} ms`;
      }
    } catch (e) {
      this.samplingStatus.style.color = "#f85149";
      this.samplingStatus.textContent = "Failed to send Ts.";
    }
  }

  async refreshPing() {
    try {
      const m = await this.pingClient.measureOnce();
      this.rxPingBox.value = `${m.rxPingMs.toFixed(2)} ms`;
      this.txPingBox.value = `${m.txPingMs.toFixed(2)} ms`;
    } catch (e) {
      this.rxPingBox.value = "ERR";
      this.txPingBox.value = "ERR";
    }
  }
}

window.addEventListener("DOMContentLoaded", () => new MainMenuController());
