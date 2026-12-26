import 'dart:async';
import 'dart:io';
import 'package:flutter/foundation.dart';
import 'package:flutter/services.dart';
import '../ffi/ugv_native_bindings.dart';

class UgvControllerService extends ChangeNotifier {
  static const List<String> _webAssetFiles = [
    'index.html',
    'control.html',
    'telemetry.html',
    'css/style.css',
    'js/ping_client.js',
    'js/main_menu.js',
    'js/control_page.js',
    'js/realtime_plot.js',
    'js/telemetry_page.js',
  ];

  late final UgvNativeBindings _native;
  Timer? _pollTimer;
  UgvSnapshot _snapshot = const UgvSnapshot();
  String _statusMessage = 'Initializing native C core...';

  UgvSnapshot get snapshot => _snapshot;
  String get statusMessage => _statusMessage;

  Future<void> initialize({int initialSamplingMs = 50}) async {
    _native = UgvNativeBindings();
    _native.initCore(initialSamplingMs);

    await _deployWebAssetsToDisk();

    _pollTimer?.cancel();
    _pollTimer = Timer.periodic(const Duration(milliseconds: 120), (_) {
      _snapshot = _native.readSnapshot();
      notifyListeners();
    });

    _snapshot = _native.readSnapshot();
    _statusMessage = 'Native C Core ready (Ts = $initialSamplingMs ms)';
    notifyListeners();
  }

  Future<void> _deployWebAssetsToDisk() async {
    final filesDir = _native.getAppFilesDir();
    if (filesDir.isEmpty) return;

    final webRoot = '$filesDir/web';
    for (final rel in _webAssetFiles) {
      final content = await rootBundle.loadString('assets/web/$rel');
      final outFile = File('$webRoot/$rel');
      await outFile.parent.create(recursive: true);
      await outFile.writeAsString(content, flush: true);
    }
    _native.setWebRoot(webRoot);
  }

  bool toggleServer(String portText) {
    if (_snapshot.serverRunning) {
      _native.stopServer();
      _statusMessage = 'Server stopped.';
      _snapshot = _native.readSnapshot();
      notifyListeners();
      return true;
    }

    final port = int.tryParse(portText.trim());
    if (port == null || port < 1000 || port > 9999) {
      _statusMessage = 'Invalid port: enter a 4-digit port (1000–9999).';
      notifyListeners();
      return false;
    }

    _native.startCameras();
    final ok = _native.startServer(port);
    _statusMessage = ok
        ? 'C Server running at http://${_snapshot.ipAddress}:$port'
        : 'Failed to bind port $port.';
    _snapshot = _native.readSnapshot();
    notifyListeners();
    return ok;
  }

  void requestUsbPermission() {
    _native.requestUsbPermission();
    _statusMessage = 'Requested USB-to-LAN permission.';
    notifyListeners();
  }

  void retryCameras() {
    final ok = _native.startCameras();
    _statusMessage = ok
        ? 'Dual camera streams active.'
        : 'Waiting for Android Camera permission.';
    notifyListeners();
  }

  @override
  void dispose() {
    _pollTimer?.cancel();
    _native.shutdownCore();
    super.dispose();
  }
}
