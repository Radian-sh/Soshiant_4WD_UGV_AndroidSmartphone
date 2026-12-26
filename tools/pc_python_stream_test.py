#!/usr/bin/env python3
"""
PC Python Consumer Example for the Smartphone C CoreServer:
Reads filtered IMU/GPS/Battery telemetry, measures NTP-style directional
latency (ds(k), da(k)), and prints the live front/back MJPEG OpenCV URLs.
"""
import argparse
import json
import time
import urllib.request


def http_get_json(url: str):
    with urllib.request.urlopen(url, timeout=2.0) as resp:
        return json.loads(resp.read().decode("utf-8"))


def http_post_json(url: str, payload: dict):
    data = json.dumps(payload).encode("utf-8")
    req = urllib.request.Request(
        url, data=data, headers={"Content-Type": "application/json"}, method="POST"
    )
    with urllib.request.urlopen(req, timeout=2.0) as resp:
        return json.loads(resp.read().decode("utf-8"))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--ip", required=True, help="Smartphone static IP address")
    parser.add_argument("--port", type=int, default=8080, help="4-digit server port")
    args = parser.parse_args()

    base = f"http://{args.ip}:{args.port}"
    print(f"Connecting to UGV Smartphone Node at {base}")

    t0 = int(time.time() * 1000)
    ping_resp = http_post_json(f"{base}/api/ping", {"t0_client_ms": t0})
    t3 = int(time.time() * 1000)
    rtt = (t3 - t0) - (ping_resp["t2_server_ms"] - ping_resp["t1_server_ms"])
    print(f"[Ping] RTT={rtt:.2f} ms | Smartphone reported Tx={ping_resp['tx_ping_ms']:.2f} ms")

    telem = http_get_json(f"{base}/api/telemetry")
    print(f"[Telemetry] Ts={telem['sampling_time_ms']} ms | "
          f"Accel=({telem['accel']['x']:.2f}, {telem['accel']['y']:.2f}, {telem['accel']['z']:.2f}) m/s^2 | "
          f"Battery={telem['battery']['soc_percent']:.1f}% ({telem['battery']['voltage_mv']:.0f} mV)")

    print(f"[OpenCV] Front stream URL: {base}/stream/front")
    print(f"[OpenCV] Back  stream URL: {base}/stream/back")


if __name__ == "__main__":
    main()
