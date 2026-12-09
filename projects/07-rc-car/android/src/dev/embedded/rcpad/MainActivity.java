// RC Pad: a minimal Bluetooth Classic (SPP) remote for the car's HC-05.
// Left thumb: forward / back. Right thumb: left / right. Both can be held at once (multi-touch).
// Protocol (matches steps/10-obstacle-stop.cpp): a button press sends F B L R,
// its release sends the same letter in lowercase (f b l r), so the car always knows WHICH button
// was let go. X = stop everything (sent when the app goes to the background). D = start/abort the demo.
package dev.embedded.rcpad;

import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothManager;
import android.bluetooth.BluetoothSocket;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.List;
import java.util.UUID;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public class MainActivity extends Activity {
    // The standard Serial Port Profile id: every HC-05/HC-06 answers on it.
    static final UUID SPP = UUID.fromString("00001101-0000-1000-8000-00805F9B34FB");
    static final int COLOR_BG = 0xFF101317, COLOR_BTN = 0xFF2A3038, COLOR_PRESSED = 0xFF1E88E5;

    final Handler ui = new Handler(Looper.getMainLooper());
    final ExecutorService sender = Executors.newSingleThreadExecutor();  // keeps the letters in order
    BluetoothAdapter adapter;
    volatile BluetoothSocket socket;
    volatile OutputStream out;
    TextView status;
    SharedPreferences prefs;
    String statusText = "";               // the normal status, shown again after the demo
    int statusColor = Color.LTGRAY;

    // Must match DEMO_DELAY_MS and the sum of DEMO[] in the firmware (steps/10-obstacle-stop.cpp).
    static final long DEMO_DELAY_MS = 6000, DEMO_RUN_MS = 9300;
    long demoStart = -1;                  // -1 = no demo
    final Runnable demoTick = this::demoTick;

    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        prefs = getSharedPreferences("rcpad", MODE_PRIVATE);

        LinearLayout root = new LinearLayout(this);
        root.setBackgroundColor(COLOR_BG);
        root.setPadding(dp(16), dp(16), dp(16), dp(16));

        LinearLayout leftSide = new LinearLayout(this);           // forward above back
        leftSide.setOrientation(LinearLayout.VERTICAL);
        leftSide.addView(button("▲", 'F'), weighted(true));
        leftSide.addView(button("▼", 'B'), weighted(true));

        status = new TextView(this);                              // tap it to pick / reconnect
        status.setTextColor(Color.LTGRAY);
        status.setTextSize(16);
        status.setGravity(Gravity.CENTER);
        status.setOnClickListener(v -> chooseDevice());

        LinearLayout rightSide = new LinearLayout(this);          // left next to right
        rightSide.addView(button("◀", 'L'), weighted(false));
        rightSide.addView(button("▶", 'R'), weighted(false));

        root.addView(leftSide, new LinearLayout.LayoutParams(0, -1, 1f));
        // DEMO: the car runs a fixed ~15 s routine 6 s after the tap (time to switch to the camera);
        // a second tap aborts it. The routine itself lives in the car's firmware.
        TextView demo = new TextView(this);
        demo.setText("DEMO");
        demo.setTextSize(20);
        demo.setTextColor(Color.WHITE);
        demo.setGravity(Gravity.CENTER);
        GradientDrawable demoBg = new GradientDrawable();
        demoBg.setColor(0xFF6A1B9A);
        demoBg.setCornerRadius(dp(16));
        demo.setBackground(demoBg);
        demo.setOnClickListener(v -> toggleDemo());

        LinearLayout middle = new LinearLayout(this);
        middle.setOrientation(LinearLayout.VERTICAL);
        middle.addView(status, new LinearLayout.LayoutParams(-1, 0, 1f));
        LinearLayout.LayoutParams demoLp = new LinearLayout.LayoutParams(-1, dp(64));
        demoLp.setMargins(dp(24), dp(8), dp(24), dp(8));
        middle.addView(demo, demoLp);
        root.addView(middle, new LinearLayout.LayoutParams(0, -1, 1f));
        root.addView(rightSide, new LinearLayout.LayoutParams(0, -1, 1f));
        setContentView(root);

        BluetoothManager bm = getSystemService(BluetoothManager.class);
        adapter = bm == null ? null : bm.getAdapter();
        if (adapter == null) { setStatus("No Bluetooth on this phone", Color.RED); return; }

        if (Build.VERSION.SDK_INT >= 31
                && checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT) != PackageManager.PERMISSION_GRANTED) {
            requestPermissions(new String[]{Manifest.permission.BLUETOOTH_CONNECT}, 1);
        } else {
            autoConnect();
        }
    }

    @Override
    public void onRequestPermissionsResult(int code, String[] perms, int[] results) {
        if (results.length > 0 && results[0] == PackageManager.PERMISSION_GRANTED) autoConnect();
        else setStatus("Bluetooth permission denied", Color.RED);
    }

    // A big square that sends the upper-case letter on touch and the lower-case one on release.
    View button(String label, char cmd) {
        TextView b = new TextView(this);
        b.setText(label);
        b.setTextSize(48);
        b.setTextColor(Color.WHITE);
        b.setGravity(Gravity.CENTER);
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(COLOR_BTN);
        bg.setCornerRadius(dp(20));
        b.setBackground(bg);
        b.setOnTouchListener((v, e) -> {
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    bg.setColor(COLOR_PRESSED);
                    send(cmd);
                    return true;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL:
                    bg.setColor(COLOR_BTN);
                    send(Character.toLowerCase(cmd));
                    return true;
            }
            return true;
        });
        return b;
    }

    LinearLayout.LayoutParams weighted(boolean vertical) {
        LinearLayout.LayoutParams p = vertical
                ? new LinearLayout.LayoutParams(-1, 0, 1f)
                : new LinearLayout.LayoutParams(0, -1, 1f);
        p.setMargins(dp(8), dp(8), dp(8), dp(8));
        return p;
    }

    // Last used device if it is still paired, else the only "HC-..." device, else ask.
    void autoConnect() {
        if (!adapter.isEnabled()) { setStatus("Turn Bluetooth on,\nthen tap here", Color.YELLOW); return; }
        List<BluetoothDevice> paired = new ArrayList<>(adapter.getBondedDevices());
        String last = prefs.getString("address", null);
        BluetoothDevice hc = null;
        int hcCount = 0;
        for (BluetoothDevice d : paired) {
            if (d.getAddress().equals(last)) { connect(d); return; }
            String n = d.getName();
            if (n != null && n.toUpperCase().startsWith("HC-")) { hc = d; hcCount++; }
        }
        if (hcCount == 1) connect(hc);
        else chooseDevice();
    }

    void chooseDevice() {
        if (adapter == null) return;
        if (!adapter.isEnabled()) { setStatus("Turn Bluetooth on,\nthen tap here", Color.YELLOW); return; }
        List<BluetoothDevice> paired = new ArrayList<>(adapter.getBondedDevices());
        if (paired.isEmpty()) { setStatus("Pair the HC-05 in Android\nBluetooth settings (PIN 1234)", Color.YELLOW); return; }
        String[] names = new String[paired.size()];
        for (int i = 0; i < names.length; i++) {
            String n = paired.get(i).getName();
            names[i] = (n == null ? "?" : n) + "\n" + paired.get(i).getAddress();
        }
        new AlertDialog.Builder(this)
                .setTitle("Paired devices")
                .setItems(names, (d, i) -> connect(paired.get(i)))
                .show();
    }

    void connect(BluetoothDevice dev) {
        prefs.edit().putString("address", dev.getAddress()).apply();
        String name = dev.getName() == null ? dev.getAddress() : dev.getName();
        setStatus("Connecting to\n" + name + "…", Color.YELLOW);
        closeSocket();
        new Thread(() -> {
            BluetoothSocket s = null;
            try {
                s = dev.createRfcommSocketToServiceRecord(SPP);
                s.connect();
            } catch (IOException first) {
                try {   // some phones only manage the old "channel 1" way with these cheap modules
                    if (s != null) s.close();
                    s = (BluetoothSocket) dev.getClass().getMethod("createRfcommSocket", int.class).invoke(dev, 1);
                    s.connect();
                } catch (Exception second) {
                    setStatus("Can't connect to " + name + "\n(car on? in range?)\ntap to retry", Color.RED);
                    return;
                }
            }
            try {
                out = s.getOutputStream();
                socket = s;
            } catch (IOException e) {
                setStatus("Connection failed\ntap to retry", Color.RED);
                return;
            }
            setStatus("● " + name + "\nconnected", 0xFF43A047);
            listen(s);
        }).start();
    }

    // Reads (and ignores) what the car sends; its only job is to notice when the link drops.
    void listen(BluetoothSocket s) {
        try {
            InputStream in = s.getInputStream();
            byte[] buf = new byte[64];
            while (in.read(buf) >= 0) { /* nothing to do */ }
        } catch (IOException ignored) { }
        if (s == socket) lost();
    }

    void lost() {
        out = null;
        setStatus("Disconnected\ntap to reconnect", Color.RED);
    }

    void send(char c) {
        sender.execute(() -> {
            OutputStream o = out;
            if (o == null) return;        // not connected: drop it, never replay old presses later
            try { o.write(c); o.flush(); } catch (IOException e) { lost(); }
        });
    }

    void closeSocket() {
        BluetoothSocket s = socket;
        socket = null;
        out = null;
        if (s != null) try { s.close(); } catch (IOException ignored) { }
    }

    void setStatus(String text, int color) {
        ui.post(() -> {
            statusText = text;
            statusColor = color;
            if (demoStart < 0) showStatus();
        });
    }

    void showStatus() {
        status.setTextSize(16);
        status.setText(statusText);
        status.setTextColor(statusColor);
    }

    // The car counts the demo itself; the app only mirrors the same timing on screen.
    void toggleDemo() {
        send('D');
        if (demoStart >= 0) { endDemo(); return; }    // second tap = abort
        demoStart = android.os.SystemClock.uptimeMillis();
        demoTick();
    }

    void demoTick() {
        if (demoStart < 0) return;
        long t = android.os.SystemClock.uptimeMillis() - demoStart;
        if (t >= DEMO_DELAY_MS + DEMO_RUN_MS) { endDemo(); return; }
        status.setTextSize(56);
        status.setTextColor(0xFFCE93D8);
        if (t < DEMO_DELAY_MS) status.setText(String.valueOf((DEMO_DELAY_MS - t + 999) / 1000));
        else status.setText("DEMO\n" + (DEMO_DELAY_MS + DEMO_RUN_MS - t + 999) / 1000);
        ui.postDelayed(demoTick, 100);
    }

    void endDemo() {
        demoStart = -1;
        ui.removeCallbacks(demoTick);
        showStatus();
    }

    int dp(int v) { return Math.round(v * getResources().getDisplayMetrics().density); }

    @Override
    protected void onPause() {
        super.onPause();
        send('X');                        // app hidden: the car must not keep driving
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        sender.execute(this::closeSocket);
        sender.shutdown();
    }
}
