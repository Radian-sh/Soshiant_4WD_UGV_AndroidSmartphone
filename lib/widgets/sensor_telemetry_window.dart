import 'package:material_ui/material_ui.dart';
import '../ffi/ugv_native_bindings.dart';

class SensorTelemetryWindow extends StatelessWidget {
  final UgvSnapshot snapshot;

  const SensorTelemetryWindow({super.key, required this.snapshot});

  DataRow _imuRow(
    String name,
    double x,
    double y,
    double z,
    double p,
    double r,
    double yw,
  ) {
    return DataRow(cells: [
      DataCell(Text(name, style: const TextStyle(fontWeight: FontWeight.w600, fontSize: 11))),
      DataCell(Text(x.toStringAsFixed(2), style: const TextStyle(fontSize: 11))),
      DataCell(Text(y.toStringAsFixed(2), style: const TextStyle(fontSize: 11))),
      DataCell(Text(z.toStringAsFixed(2), style: const TextStyle(fontSize: 11))),
      DataCell(Text(p.toStringAsFixed(2), style: const TextStyle(fontSize: 11))),
      DataCell(Text(r.toStringAsFixed(2), style: const TextStyle(fontSize: 11))),
      DataCell(Text(yw.toStringAsFixed(2), style: const TextStyle(fontSize: 11))),
    ]);
  }

  @override
  Widget build(BuildContext context) {
    final tsController = TextEditingController(text: '${snapshot.samplingTimeMs} ms');

    return Card(
      color: const Color(0xFF161B22),
      shape: RoundedRectangleBorder(
        borderRadius: BorderRadius.circular(10),
        side: const BorderSide(color: Color(0xFF30363D)),
      ),
      child: Padding(
        padding: const EdgeInsets.all(10),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                const Text(
                  'Filtered Sensors Telemetry (Butterworth C Core)',
                  style: TextStyle(
                    color: Color(0xFF79C0FF),
                    fontWeight: FontWeight.bold,
                    fontSize: 13,
                  ),
                ),
                SizedBox(
                  width: 155,
                  height: 34,
                  child: TextField(
                    controller: tsController,
                    readOnly: true,
                    style: const TextStyle(fontSize: 12, color: Colors.lightBlueAccent),
                    decoration: const InputDecoration(
                      labelText: 'Sampling Time (Ts)',
                      labelStyle: TextStyle(fontSize: 10),
                      border: OutlineInputBorder(),
                      isDense: true,
                      contentPadding: EdgeInsets.symmetric(horizontal: 8, vertical: 6),
                    ),
                  ),
                ),
              ],
            ),
            const SizedBox(height: 8),
            Expanded(
              child: SingleChildScrollView(
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    SingleChildScrollView(
                      scrollDirection: Axis.horizontal,
                      child: DataTable(
                        headingRowHeight: 28,
                        dataRowMinHeight: 26,
                        dataRowMaxHeight: 28,
                        columnSpacing: 14,
                        columns: const [
                          DataColumn(label: Text('IMU Sensor', style: TextStyle(fontSize: 11))),
                          DataColumn(label: Text('X', style: TextStyle(fontSize: 11))),
                          DataColumn(label: Text('Y', style: TextStyle(fontSize: 11))),
                          DataColumn(label: Text('Z', style: TextStyle(fontSize: 11))),
                          DataColumn(label: Text('Pitch', style: TextStyle(fontSize: 11))),
                          DataColumn(label: Text('Roll', style: TextStyle(fontSize: 11))),
                          DataColumn(label: Text('Yaw', style: TextStyle(fontSize: 11))),
                        ],
                        rows: [
                          _imuRow('Accel (m/s²)', snapshot.ax, snapshot.ay, snapshot.az,
                              snapshot.aPitch, snapshot.aRoll, snapshot.aYaw),
                          _imuRow('Gyro (rad/s)', snapshot.gx, snapshot.gy, snapshot.gz,
                              snapshot.gPitch, snapshot.gRoll, snapshot.gYaw),
                          _imuRow('Mag (µT)', snapshot.mx, snapshot.my, snapshot.mz,
                              snapshot.mPitch, snapshot.mRoll, snapshot.mYaw),
                        ],
                      ),
                    ),
                    const Divider(color: Color(0xFF30363D)),
                    SingleChildScrollView(
                      scrollDirection: Axis.horizontal,
                      child: DataTable(
                        headingRowHeight: 26,
                        dataRowMinHeight: 24,
                        dataRowMaxHeight: 26,
                        columnSpacing: 18,
                        columns: const [
                          DataColumn(label: Text('Subsystem', style: TextStyle(fontSize: 11))),
                          DataColumn(label: Text('Field 1', style: TextStyle(fontSize: 11))),
                          DataColumn(label: Text('Field 2', style: TextStyle(fontSize: 11))),
                          DataColumn(label: Text('Field 3', style: TextStyle(fontSize: 11))),
                        ],
                        rows: [
                          DataRow(cells: [
                            const DataCell(Text('GPS', style: TextStyle(fontWeight: FontWeight.w600, fontSize: 11))),
                            DataCell(Text('Lat: ${snapshot.lat.toStringAsFixed(6)}', style: const TextStyle(fontSize: 11))),
                            DataCell(Text('Lon: ${snapshot.lon.toStringAsFixed(6)}', style: const TextStyle(fontSize: 11))),
                            DataCell(Text('Alt: ${snapshot.alt.toStringAsFixed(1)} m', style: const TextStyle(fontSize: 11))),
                          ]),
                          DataRow(cells: [
                            const DataCell(Text('Battery', style: TextStyle(fontWeight: FontWeight.w600, fontSize: 11))),
                            DataCell(Text('SoC: ${snapshot.socPct.toStringAsFixed(1)} %', style: const TextStyle(fontSize: 11))),
                            DataCell(Text('Volt: ${snapshot.voltageMv.toStringAsFixed(0)} mV', style: const TextStyle(fontSize: 11))),
                            DataCell(Text('Temp: ${snapshot.tempC.toStringAsFixed(1)} °C', style: const TextStyle(fontSize: 11))),
                          ]),
                        ],
                      ),
                    ),
                  ],
                ),
              ),
            ),
          ],
        ),
      ),
    );
  }
}
