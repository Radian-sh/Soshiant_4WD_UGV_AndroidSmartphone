import 'package:flutter_test/flutter_test.dart';
import 'package:ugv_cps_app/ffi/ugv_native_bindings.dart';

void main() {
  test('UgvSnapshot default values are valid', () {
    const snap = UgvSnapshot();
    expect(snap.samplingTimeMs, 50);
    expect(snap.serverPort, 8080);
    expect(snap.usbConnected, false);
    expect(snap.lanConnected, false);
  });
}
