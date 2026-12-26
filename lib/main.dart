import 'package:material_ui/material_ui.dart';
import 'package:flutter/services.dart';
import 'screens/ugv_dashboard_screen.dart';

Future<void> main() async {
  WidgetsFlutterBinding.ensureInitialized();
  await SystemChrome.setPreferredOrientations([
    DeviceOrientation.landscapeLeft,
    DeviceOrientation.landscapeRight,
  ]);
  runApp(const UgvCpsApp());
}

class UgvCpsApp extends StatelessWidget {
  const UgvCpsApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'Soshiant UGV I',
      debugShowCheckedModeBanner: false,
      theme: ThemeData.dark(useMaterial3: true).copyWith(
        scaffoldBackgroundColor: const Color(0xFF0D1117),
      ),
      home: const UgvDashboardScreen(),
    );
  }
}
