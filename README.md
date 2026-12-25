# UGV CPS Smartphone Payload App (C Core + Dart/Flutter UI + JS Web Server)

Modular, class-based Android application repository built automatically into an installable `.apk` via **GitHub Actions**.

## Module & Class Architecture

| Req | Class / Module | Language | File Path |
| :--- | :--- | :--- | :--- |
| **1** | `DisplayConfig` | C (+ JNI HAL) | `native/include/display_config.h`, `native/src/display_config.c` |
| **2** | `PowerWakeManager` | C (+ JNI HAL + Foreground Service) | `native/include/power_wake_manager.h`, `native/src/power_wake_manager.c`, `android_overlay/java/.../UgvForegroundService.java` |
| **3** | `SensorTelemetry` + `Butterworth3Axis` | C (Android NDK `ASensorManager`) | `native/include/sensor_telemetry.h`, `native/src/sensor_telemetry.c`, `native/src/butterworth_filter.c` |
| **4** | `DualCameraManager` | C (Android NDK `Camera2` + `AImageReader`) | `native/include/dual_camera_manager.h`, `native/src/dual_camera_manager.c` |
| **5a** | `CoreServer` | C (POSIX multithreaded HTTP/MJPEG/API) | `native/include/core_server.h`, `native/src/core_server.c` |
| **5b** | `MainMenuController`, `ControlPageController`, `CircularJoystick`, `TelemetryPageController`, `Realtime3AxisPlot`, `PingClient` | JavaScript + HTML5/CSS | `assets/web/index.html`, `control.html`, `telemetry.html`, `js/*.js` |
| **6** | `UsbEthernetManager` | C (`getifaddrs` + USB/Connectivity HAL) | `native/include/usb_ethernet_manager.h`, `native/src/usb_ethernet_manager.c` |
| **7** | `UgvNativeBindings`, `UgvControllerService`, `UgvDashboardScreen`, `EthernetStatusWindow`, `SensorTelemetryWindow`, `ServerControlWindow` | Dart (`dart:ffi` + Flutter) | `lib/**` |

## Building the `.apk` in GitHub Actions

1. Unzip `ugv_cps_smartphone_app.zip` and push the contents of `ugv_cps_smartphone_app/` to a new GitHub repository (`main` branch).
2. Open the **Actions** tab in GitHub — workflow **Build UGV CPS Android APK** runs automatically (or click **Run workflow**).
3. Download **`ugv-cps-release-apk`** (or **`ugv-cps-debug-apk`**) from the workflow **Artifacts** section and install it on your Android smartphone.

## PC Python Integration (Vision & RL DDPG)

Once the server is turned **ON** in the smartphone UI at `<IP>:<PORT>`:
- `GET http://<IP>:<PORT>/api/telemetry` — Butterworth-filtered IMU (`x,y,z` & `pitch,roll,yaw`), GPS, Battery, Pings, Sampling Time Ts (JSON)
- `GET http://<IP>:<PORT>/api/telemetry/binary` — Packed C struct snapshot (`UgvTelemetrySnapshot`)
- `GET http://<IP>:<PORT>/stream/front` & `/stream/back` — Live MJPEG streams for OpenCV (`cv2.VideoCapture`)
- `POST http://<IP>:<PORT>/api/control` — Send `{"mode": 1, "throttle": ..., "steering": ..., "estop": 0}`
- `POST http://<IP>:<PORT>/api/ping` — Measure directional latency ds(k) and da(k)
