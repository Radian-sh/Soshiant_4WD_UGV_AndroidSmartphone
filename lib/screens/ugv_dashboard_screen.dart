import 'package:material_ui/material_ui.dart';
import '../services/ugv_controller_service.dart';
import '../widgets/ethernet_status_window.dart';
import '../widgets/sensor_telemetry_window.dart';
import '../widgets/server_control_window.dart';

class UgvDashboardScreen extends StatefulWidget {
  const UgvDashboardScreen({super.key});

  @override
  State<UgvDashboardScreen> createState() => _UgvDashboardScreenState();
}

class _UgvDashboardScreenState extends State<UgvDashboardScreen> {
  final UgvControllerService _service = UgvControllerService();
  final TextEditingController _portController = TextEditingController(text: '8080');

  @override
  void initState() {
    super.initState();
    _service.addListener(_onServiceChanged);
    _service.initialize(initialSamplingMs: 50);
  }

  void _onServiceChanged() {
    if (mounted) setState(() {});
  }

  @override
  void dispose() {
    _service.removeListener(_onServiceChanged);
    _service.dispose();
    _portController.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final snap = _service.snapshot;

    return Scaffold(
      backgroundColor: const Color(0xFF0D1117),
      appBar: AppBar(
        toolbarHeight: 38,
        backgroundColor: const Color(0xFF161B22),
        title: const Text(
          'UGV CPS Smartphone Payload Node',
          style: TextStyle(fontSize: 14, fontWeight: FontWeight.bold),
        ),
        actions: [
          Center(
            child: Padding(
              padding: const EdgeInsets.only(right: 12),
              child: Text(
                _service.statusMessage,
                style: const TextStyle(fontSize: 11, color: Colors.white70),
              ),
            ),
          ),
        ],
      ),
      body: Padding(
        padding: const EdgeInsets.all(6),
        child: Row(
          crossAxisAlignment: CrossAxisAlignment.stretch,
          children: [
            SizedBox(
              width: 280,
              child: SingleChildScrollView(
                child: Column(
                  children: [
                    EthernetStatusWindow(
                      snapshot: snap,
                      onRequestUsbPermission: _service.requestUsbPermission,
                      onRetryCameras: _service.retryCameras,
                    ),
                    const SizedBox(height: 6),
                    ServerControlWindow(
                      snapshot: snap,
                      portController: _portController,
                      onToggleServer: () => _service.toggleServer(_portController.text),
                    ),
                  ],
                ),
              ),
            ),
            const SizedBox(width: 6),
            Expanded(
              child: SensorTelemetryWindow(snapshot: snap),
            ),
          ],
        ),
      ),
    );
  }
}
