class PingClient {
  constructor(baseUrl = "") {
    this.baseUrl = baseUrl;
    this.clockOffsetMs = 0;
    this.offsetInitialized = false;
    this.rxPingMs = 0;
    this.txPingMs = 0;
    this.rttMs = 0;
  }

  async measureOnce() {
    const t0 = Date.now();
    const payload = {
      t0_client_ms: t0,
      rx_ping_ms: this.rxPingMs,
      rtt_ms: this.rttMs,
      clock_offset_ms: this.clockOffsetMs,
    };

    const res = await fetch(`${this.baseUrl}/api/ping`, {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(payload),
    });
    const t3 = Date.now();
    const data = await res.json();

    const t1 = Number(data.t1_server_ms);
    const t2 = Number(data.t2_server_ms);

    const rtt = Math.max(0, (t3 - t0) - (t2 - t1));
    const sampleOffset = ((t1 - t0) + (t2 - t3)) / 2.0;

    if (!this.offsetInitialized) {
      this.clockOffsetMs = sampleOffset;
      this.offsetInitialized = true;
    } else {
      this.clockOffsetMs = 0.85 * this.clockOffsetMs + 0.15 * sampleOffset;
    }

    let rx = (t3 - t2) + this.clockOffsetMs;
    if (rx < 0 || rx > rtt * 1.5) rx = rtt / 2.0;

    this.rttMs = rtt;
    this.rxPingMs = rx;
    this.txPingMs = Number(data.tx_ping_ms ?? rtt / 2.0);

    return {
      rxPingMs: this.rxPingMs,
      txPingMs: this.txPingMs,
      rttMs: this.rttMs,
    };
  }
}
