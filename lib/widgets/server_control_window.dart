import 'package:material_ui/material_ui.dart';
import 'package:flutter/services.dart';
import '../ffi/ugv_native_bindings.dart';

class ServerControlWindow extends StatelessWidget {
  final UgvSnapshot snapshot;
  final TextEditingController portController;
  final VoidCallback onToggleServer;

  const ServerControlWindow({
    super.key,
    required this.snapshot,
    required this.portController,
    required this.onToggleServer,
  });

  @override
  Widget build(BuildContext context) {
    final ipController = TextEditingController(text: snapshot.ipAddress);
    final rxPingController = TextEditingController(text: '${snapshot.txPingMs.toStringAsFixed(2)} ms');
    final txPingController = TextEditingController(text: '${snapshot.rxPingMs.toStringAsFixed(2)} ms');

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
            const Text(
              'Smartphone Web Server (C + JS)',
              style: TextStyle(
                color: Color(0xFF79C0FF),
                fontWeight: FontWeight.bold,
                fontSize: 13,
              ),
            ),
            const SizedBox(height: 8),
            Row(
              children: [
                Expanded(
                  flex: 3,
                  child: TextField(
                    controller: ipController,
                    readOnly: true,
                    style: const TextStyle(fontSize: 12),
                    decoration: const InputDecoration(
                      labelText: 'Smartphone IP',
                      labelStyle: TextStyle(fontSize: 10),
                      border: OutlineInputBorder(),
                      isDense: true,
                    ),
                  ),
                ),
                const SizedBox(width: 6),
                Expanded(
                  flex: 2,
                  child: TextField(
                    controller: portController,
                    enabled: !snapshot.serverRunning,
                    keyboardType: TextInputType.number,
                    inputFormatters: [
                      FilteringTextInputFormatter.digitsOnly,
                      LengthLimitingTextInputFormatter(4),
                    ],
                    style: const TextStyle(fontSize: 12),
                    decoration: const InputDecoration(
                      labelText: 'Port (4 digits)',
                      labelStyle: TextStyle(fontSize: 10),
                      border: OutlineInputBorder(),
                      isDense: true,
                    ),
                  ),
                ),
              ],
            ),
            const SizedBox(height: 8),
            SizedBox(
              width: double.infinity,
              child: ElevatedButton.icon(
                onPressed: onToggleServer,
                icon: Icon(snapshot.serverRunning ? Icons.stop : Icons.play_arrow, size: 16),
                label: Text(
                  snapshot.serverRunning ? 'Turn Server OFF' : 'Turn Server ON',
                  style: const TextStyle(fontSize: 12, fontWeight: FontWeight.bold),
                ),
                style: ElevatedButton.styleFrom(
                  backgroundColor: snapshot.serverRunning ? Colors.redAccent : Colors.green,
                  foregroundColor: Colors.white,
                  padding: const EdgeInsets.symmetric(vertical: 8),
                ),
              ),
            ),
            const SizedBox(height: 8),
            Row(
              children: [
                Expanded(
                  child: TextField(
                    controller: rxPingController,
                    readOnly: true,
                    style: const TextStyle(fontSize: 11, color: Colors.amberAccent),
                    decoration: const InputDecoration(
                      labelText: 'Rx from Operator',
                      labelStyle: TextStyle(fontSize: 10),
                      border: OutlineInputBorder(),
                      isDense: true,
                    ),
                  ),
                ),
                const SizedBox(width: 6),
                Expanded(
                  child: TextField(
                    controller: txPingController,
                    readOnly: true,
                    style: const TextStyle(fontSize: 11, color: Colors.greenAccent),
                    decoration: const InputDecoration(
                      labelText: 'Tx from Phone',
                      labelStyle: TextStyle(fontSize: 10),
                      border: OutlineInputBorder(),
                      isDense: true,
                    ),
                  ),
                ),
              ],
            ),
          ],
        ),
      ),
    );
  }
}
