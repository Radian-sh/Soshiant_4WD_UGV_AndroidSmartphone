import 'dart:convert';
import 'dart:ffi';
import 'dart:io';
import 'package:ffi/ffi.dart';

final class UgvImuSensorDataNative extends Struct {
  @Double()
  external double x;
  @Double()
  external double y;
  @Double()
  external double z;
  @Double()
  external double pitch;
  @Double()
  external double roll;
  @Double()
  external double yaw;
}

final class UgvGpsDataNative extends Struct {
  @Double()
  external double latitude;
  @Double()
  external double longitude;
  @Double()
  external double altitude;
  @Int32()
  external int hasFix;
  @Int32()
  external int reserved;
}

final class UgvBatteryDataNative extends Struct {
  @Double()
  external double socPercent;
  @Double()
  external double voltageMv;
  @Double()
  external double temperatureC;
}

final class UgvPingMetricsNative extends Struct {
  @Double()
  external double rxPingMs;
  @Double()
  external double txPingMs;
  @Double()
  external double rttMs;
  @Double()
  external double clockOffsetMs;
  @Int64()
  external int lastSyncMs;
}

final class UgvControlCommandNative extends Struct {
  @Int32()
  external int mode;
  @Int32()
  external int emergencyStop;
  @Double()
  external double throttle;
  @Double()
  external double steering;
  @Int64()
  external int commandSeq;
}

final class UgvTelemetrySnapshotNative extends Struct {
  external UgvImuSensorDataNative accel;
  external UgvImuSensorDataNative gyro;
  external UgvImuSensorDataNative mag;
  external UgvGpsDataNative gps;
  external UgvBatteryDataNative battery;
  external UgvPingMetricsNative ping;
  external UgvControlCommandNative control;

  @Int32()
  external int samplingTimeMs;
  @Int32()
  external int usbConnected;
  @Int32()
  external int lanConnected;
  @Int32()
  external int serverRunning;
  @Int32()
  external int serverPort;
  @Int32()
  external int frontCamActive;
  @Int32()
  external int backCamActive;
  @Int32()
  external int landscapeLocked;
  @Int32()
  external int screenWakeActive;
  @Int32()
  external int sleepServiceActive;
  @Int64()
  external int timestampMs;

  @Array(64)
  external Array<Uint8> ipAddress;
}

class UgvSnapshot {
  final double ax, ay, az, aPitch, aRoll, aYaw;
  final double gx, gy, gz, gPitch, gRoll, gYaw;
  final double mx, my, mz, mPitch, mRoll, mYaw;
  final double lat, lon, alt;
  final bool gpsFix;
  final double socPct, voltageMv, tempC;
  final double rxPingMs, txPingMs;
  final int samplingTimeMs;
  final bool usbConnected;
  final bool lanConnected;
  final bool serverRunning;
  final int serverPort;
  final bool frontCamActive;
  final bool backCamActive;
  final String ipAddress;

  const UgvSnapshot({
    this.ax = 0,
    this.ay = 0,
    this.az = 0,
    this.aPitch = 0,
    this.aRoll = 0,
    this.aYaw = 0,
    this.gx = 0,
    this.gy = 0,
    this.gz = 0,
    this.gPitch = 0,
    this.gRoll = 0,
    this.gYaw = 0,
    this.mx = 0,
    this.my = 0,
    this.mz = 0,
    this.mPitch = 0,
    this.mRoll = 0,
    this.mYaw = 0,
    this.lat = 0,
    this.lon = 0,
    this.alt = 0,
    this.gpsFix = false,
    this.socPct = 0,
    this.voltageMv = 0,
    this.tempC = 0,
    this.rxPingMs = 0,
    this.txPingMs = 0,
    this.samplingTimeMs = 50,
    this.usbConnected = false,
    this.lanConnected = false,
    this.serverRunning = false,
    this.serverPort = 8080,
    this.frontCamActive = false,
    this.backCamActive = false,
    this.ipAddress = '0.0.0.0',
  });
}

class UgvNativeBindings {
  late final DynamicLibrary _lib;

  late final int Function(int) _init;
  late final void Function() _shutdown;
  late final int Function() _enforceLandscape;
  late final int Function() _enableWakeAndSleep;
  late final void Function(int) _setSamplingMs;
  late final int Function() _startCameras;
  late final void Function(Pointer<Utf8>) _setWebRoot;
  late final int Function(int) _startServer;
  late final void Function() _stopServer;
  late final int Function() _requestUsbPermission;
  late final int Function(Pointer<Uint8>, int) _getAppFilesDir;
  late final void Function(Pointer<UgvTelemetrySnapshotNative>) _getSnapshot;

  UgvNativeBindings() {
    _lib = Platform.isAndroid
        ? DynamicLibrary.open('libugv_core.so')
        : DynamicLibrary.process();

    _init = _lib.lookupFunction<Int32 Function(Int32), int Function(int)>('ugv_core_init');
    _shutdown = _lib.lookupFunction<Void Function(), void Function()>('ugv_core_shutdown');
    _enforceLandscape = _lib.lookupFunction<Int32 Function(), int Function()>('ugv_core_enforce_landscape');
    _enableWakeAndSleep = _lib.lookupFunction<Int32 Function(), int Function()>('ugv_core_enable_wake_and_sleep_permissions');
    _setSamplingMs = _lib.lookupFunction<Void Function(Int32), void Function(int)>('ugv_core_set_sampling_ms');
    _startCameras = _lib.lookupFunction<Int32 Function(), int Function()>('ugv_core_start_cameras');
    _setWebRoot = _lib.lookupFunction<Void Function(Pointer<Utf8>), void Function(Pointer<Utf8>)>('ugv_core_set_web_root');
    _startServer = _lib.lookupFunction<Int32 Function(Int32), int Function(int)>('ugv_core_start_server');
    _stopServer = _lib.lookupFunction<Void Function(), void Function()>('ugv_core_stop_server');
    _requestUsbPermission = _lib.lookupFunction<Int32 Function(), int Function()>('ugv_core_request_usb_permission');
    _getAppFilesDir = _lib.lookupFunction<Int32 Function(Pointer<Uint8>, Int32), int Function(Pointer<Uint8>, int)>('ugv_core_get_app_files_dir');
    _getSnapshot = _lib.lookupFunction<Void Function(Pointer<UgvTelemetrySnapshotNative>), void Function(Pointer<UgvTelemetrySnapshotNative>)>('ugv_core_get_snapshot');
  }

  bool initCore(int initialSamplingMs) => _init(initialSamplingMs) != 0;
  void shutdownCore() => _shutdown();
  bool enforceLandscape() => _enforceLandscape() != 0;
  bool enableWakeAndSleep() => _enableWakeAndSleep() != 0;
  void setSamplingMs(int ms) => _setSamplingMs(ms);
  bool startCameras() => _startCameras() != 0;
  bool startServer(int port) => _startServer(port) != 0;
  void stopServer() => _stopServer();
  bool requestUsbPermission() => _requestUsbPermission() != 0;

  void setWebRoot(String path) {
    final ptr = path.toNativeUtf8();
    try {
      _setWebRoot(ptr);
    } finally {
      calloc.free(ptr);
    }
  }

  String getAppFilesDir() {
    final buf = calloc<Uint8>(512);
    try {
      final ok = _getAppFilesDir(buf, 512);
      if (ok == 0) return '';
      final bytes = <int>[];
      for (int i = 0; i < 512; i++) {
        final b = buf[i];
        if (b == 0) break;
        bytes.add(b);
      }
      return utf8.decode(bytes, allowMalformed: true);
    } finally {
      calloc.free(buf);
    }
  }

  UgvSnapshot readSnapshot() {
    final ptr = calloc<UgvTelemetrySnapshotNative>();
    try {
      _getSnapshot(ptr);
      final s = ptr.ref;

      final ipBytes = <int>[];
      for (int i = 0; i < 64; i++) {
        final b = s.ipAddress[i];
        if (b == 0) break;
        ipBytes.add(b);
      }
      final ipStr = ipBytes.isEmpty ? '0.0.0.0' : utf8.decode(ipBytes, allowMalformed: true);

      return UgvSnapshot(
        ax: s.accel.x,
        ay: s.accel.y,
        az: s.accel.z,
        aPitch: s.accel.pitch,
        aRoll: s.accel.roll,
        aYaw: s.accel.yaw,
        gx: s.gyro.x,
        gy: s.gyro.y,
        gz: s.gyro.z,
        gPitch: s.gyro.pitch,
        gRoll: s.gyro.roll,
        gYaw: s.gyro.yaw,
        mx: s.mag.x,
        my: s.mag.y,
        mz: s.mag.z,
        mPitch: s.mag.pitch,
        mRoll: s.mag.roll,
        mYaw: s.mag.yaw,
        lat: s.gps.latitude,
        lon: s.gps.longitude,
        alt: s.gps.altitude,
        gpsFix: s.gps.hasFix != 0,
        socPct: s.battery.socPercent,
        voltageMv: s.battery.voltageMv,
        tempC: s.battery.temperatureC,
        rxPingMs: s.ping.rxPingMs,
        txPingMs: s.ping.txPingMs,
        samplingTimeMs: s.samplingTimeMs,
        usbConnected: s.usbConnected != 0,
        lanConnected: s.lanConnected != 0,
        serverRunning: s.serverRunning != 0,
        serverPort: s.serverPort,
        frontCamActive: s.frontCamActive != 0,
        backCamActive: s.backCamActive != 0,
        ipAddress: ipStr,
      );
    } finally {
      calloc.free(ptr);
    }
  }
}
