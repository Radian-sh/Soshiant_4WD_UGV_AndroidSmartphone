package com.ugvcps.ugv_cps_app;

import android.Manifest;
import android.annotation.SuppressLint;
import android.app.PendingIntent;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageManager;
import android.hardware.usb.UsbDevice;
import android.hardware.usb.UsbManager;
import android.location.Location;
import android.location.LocationListener;
import android.location.LocationManager;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.net.Uri;
import android.os.BatteryManager;
import android.os.Build;
import android.os.Bundle;
import android.os.PowerManager;
import android.provider.Settings;
import android.view.WindowManager;

import java.util.HashMap;

import io.flutter.embedding.android.FlutterActivity;

public class MainActivity extends FlutterActivity implements LocationListener {
    private static final int REQ_PERMISSIONS = 1001;
    private static final String ACTION_USB_PERMISSION = "com.ugvcps.ugv_cps_app.USB_PERMISSION";

    static {
        System.loadLibrary("ugv_core");
    }

    private native void nativeInitBridge();
    private native void nativePushGps(double lat, double lon, double alt, int hasFix);
    private native void nativePushBattery(double socPct, double voltageMv, double tempC);

    private LocationManager locationManager;
    private boolean batteryReceiverRegistered = false;

    private final BroadcastReceiver batteryReceiver = new BroadcastReceiver() {
        @Override
        public void onReceive(Context context, Intent intent) {
            if (intent == null) return;
            int level = intent.getIntExtra(BatteryManager.EXTRA_LEVEL, -1);
            int scale = intent.getIntExtra(BatteryManager.EXTRA_SCALE, 100);
            int voltageMv = intent.getIntExtra(BatteryManager.EXTRA_VOLTAGE, 0);
            int tempTenths = intent.getIntExtra(BatteryManager.EXTRA_TEMPERATURE, 0);

            double soc = (level >= 0 && scale > 0) ? (100.0 * level / scale) : 0.0;
            double tempC = tempTenths / 10.0;
            nativePushBattery(soc, (double) voltageMv, tempC);
        }
    };

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        nativeInitBridge();
        registerBatteryTelemetry();
        startGpsIfPermitted();
    }

    @Override
    protected void onDestroy() {
        if (batteryReceiverRegistered) {
            unregisterReceiver(batteryReceiver);
            batteryReceiverRegistered = false;
        }
        if (locationManager != null) {
            locationManager.removeUpdates(this);
        }
        super.onDestroy();
    }

    private void registerBatteryTelemetry() {
        if (!batteryReceiverRegistered) {
            IntentFilter filter = new IntentFilter(Intent.ACTION_BATTERY_CHANGED);
            Intent sticky = registerReceiver(batteryReceiver, filter);
            batteryReceiverRegistered = true;
            if (sticky != null) {
                batteryReceiver.onReceive(this, sticky);
            }
        }
    }

    @SuppressLint("MissingPermission")
    private void startGpsIfPermitted() {
        if (checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) != PackageManager.PERMISSION_GRANTED) {
            return;
        }
        locationManager = (LocationManager) getSystemService(Context.LOCATION_SERVICE);
        if (locationManager != null) {
            try {
                if (locationManager.isProviderEnabled(LocationManager.GPS_PROVIDER)) {
                    locationManager.requestLocationUpdates(LocationManager.GPS_PROVIDER, 500, 0f, this);
                    Location last = locationManager.getLastKnownLocation(LocationManager.GPS_PROVIDER);
                    if (last != null) onLocationChanged(last);
                }
                if (locationManager.isProviderEnabled(LocationManager.NETWORK_PROVIDER)) {
                    locationManager.requestLocationUpdates(LocationManager.NETWORK_PROVIDER, 1000, 0f, this);
                }
            } catch (Exception ignored) {}
        }
    }

    @Override
    public void onLocationChanged(Location loc) {
        if (loc != null) {
            nativePushGps(loc.getLatitude(), loc.getLongitude(), loc.getAltitude(), 1);
        }
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        if (requestCode == REQ_PERMISSIONS) {
            startGpsIfPermitted();
        }
    }

    public boolean halSetLandscapeMode() {
        runOnUiThread(() -> setRequestedOrientation(ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE));
        return true;
    }

    public boolean halEnableKeepScreenOn() {
        runOnUiThread(() -> getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON));
        return true;
    }

    @SuppressLint("BatteryLife")
    public boolean halEnableBackgroundSleepExecution() {
        try {
            Intent svc = new Intent(this, UgvForegroundService.class);
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                startForegroundService(svc);
            } else {
                startService(svc);
            }
            PowerManager pm = (PowerManager) getSystemService(Context.POWER_SERVICE);
            if (pm != null && !pm.isIgnoringBatteryOptimizations(getPackageName())) {
                runOnUiThread(() -> {
                    try {
                        Intent intent = new Intent(Settings.ACTION_REQUEST_IGNORE_BATTERY_OPTIMIZATIONS);
                        intent.setData(Uri.parse("package:" + getPackageName()));
                        startActivity(intent);
                    } catch (Exception ignored) {}
                });
            }
            return true;
        } catch (Exception e) {
            return false;
        }
    }

    public boolean halHasCameraPermission() {
        return checkSelfPermission(Manifest.permission.CAMERA) == PackageManager.PERMISSION_GRANTED;
    }

    public boolean halRequestCameraPermission() {
        if (halHasCameraPermission()) return true;
        runOnUiThread(() -> requestPermissions(new String[]{
                Manifest.permission.CAMERA,
                Manifest.permission.ACCESS_FINE_LOCATION,
                Manifest.permission.ACCESS_COARSE_LOCATION
        }, REQ_PERMISSIONS));
        return false;
    }

    public boolean halRequestLocationPermission() {
        if (checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) == PackageManager.PERMISSION_GRANTED) {
            runOnUiThread(this::startGpsIfPermitted);
            return true;
        }
        runOnUiThread(() -> requestPermissions(new String[]{
                Manifest.permission.ACCESS_FINE_LOCATION,
                Manifest.permission.ACCESS_COARSE_LOCATION,
                Manifest.permission.CAMERA
        }, REQ_PERMISSIONS));
        return false;
    }

    public boolean halRequestUsbEthernetPermission() {
        UsbManager usbMgr = (UsbManager) getSystemService(Context.USB_SERVICE);
        if (usbMgr == null) return false;
        HashMap<String, UsbDevice> devices = usbMgr.getDeviceList();
        if (devices == null || devices.isEmpty()) return false;

        int flags = (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M)
                ? PendingIntent.FLAG_IMMUTABLE : 0;
        PendingIntent pi = PendingIntent.getBroadcast(this, 0, new Intent(ACTION_USB_PERMISSION), flags);
        for (UsbDevice dev : devices.values()) {
            if (!usbMgr.hasPermission(dev)) {
                usbMgr.requestPermission(dev, pi);
            }
        }
        return true;
    }

    public boolean halIsUsbDeviceConnected() {
        UsbManager usbMgr = (UsbManager) getSystemService(Context.USB_SERVICE);
        if (usbMgr == null) return false;
        HashMap<String, UsbDevice> devices = usbMgr.getDeviceList();
        return (devices != null && !devices.isEmpty());
    }

    public boolean halIsEthernetConnected() {
        ConnectivityManager cm = (ConnectivityManager) getSystemService(Context.CONNECTIVITY_SERVICE);
        if (cm == null) return false;
        Network[] networks = cm.getAllNetworks();
        for (Network net : networks) {
            NetworkCapabilities caps = cm.getNetworkCapabilities(net);
            if (caps != null && caps.hasTransport(NetworkCapabilities.TRANSPORT_ETHERNET)) {
                return true;
            }
        }
        return false;
    }

    public String halGetFilesDir() {
        return getFilesDir().getAbsolutePath();
    }
}
