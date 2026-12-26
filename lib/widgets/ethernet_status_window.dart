import 'package:material_ui/material_ui.dart';
import '../ffi/ugv_native_bindings.dart';

class EthernetStatusWindow extends StatelessWidget {
  final UgvSnapshot snapshot;
  final VoidCallback onRequestUsbPermission;
  final VoidCallback onRetryCameras;

  const EthernetStatusWindow({
    super.key,
    required this.snapshot,
    required this.onRequestUsbPermission,
    required this.onRetryCameras,
  });

  @override
  Widget build(BuildContext context) {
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
              'Ethernet via USB (USB-to-LAN)',
              style: TextStyle(
                color: Color(0xFF79C0FF),
                fontWeight: FontWeight.bold,
                fontSize: 13,
              ),
            ),
            const SizedBox(height: 6),
            CheckboxListTile(
              dense: true,
              contentPadding: EdgeInsets.zero,
              controlAffinity: ListTileControlAffinity.leading,
              title: const Text('USB Connection', style: TextStyle(fontSize: 12)),
              subtitle: Text(
                snapshot.usbConnected ? 'USB Device Open' : 'Disconnected',
                style: TextStyle(
                  fontSize: 10,
                  color: snapshot.usbConnected ? Colors.greenAccent : Colors.grey,
                ),
              ),
              value: snapshot.usbConnected,
              onChanged: (_) {},
            ),
            CheckboxListTile(
              dense: true,
              contentPadding: EdgeInsets.zero,
              controlAffinity: ListTileControlAffinity.leading,
              title: const Text('LAN Connection', style: TextStyle(fontSize: 12)),
              subtitle: Text(
                snapshot.lanConnected ? 'Ethernet Interface Open' : 'No LAN Link',
                style: TextStyle(
                  fontSize: 10,
                  color: snapshot.lanConnected ? Colors.greenAccent : Colors.grey,
                ),
              ),
              value: snapshot.lanConnected,
              onChanged: (_) {},
            ),
            const SizedBox(height: 6),
            Row(
              children: [
                Expanded(
                  child: OutlinedButton(
                    onPressed: onRequestUsbPermission,
                    style: OutlinedButton.styleFrom(
                      padding: const EdgeInsets.symmetric(vertical: 6),
                    ),
                    child: const Text('USB Perm', style: TextStyle(fontSize: 11)),
                  ),
                ),
                const SizedBox(width: 6),
                Expanded(
                  child: OutlinedButton(
                    onPressed: onRetryCameras,
                    style: OutlinedButton.styleFrom(
                      padding: const EdgeInsets.symmetric(vertical: 6),
                    ),
                    child: Text(
                      'Cams (${snapshot.frontCamActive ? "F" : "-"}/${snapshot.backCamActive ? "B" : "-"})',
                      style: const TextStyle(fontSize: 11),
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
