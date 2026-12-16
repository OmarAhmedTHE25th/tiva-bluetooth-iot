package com.tivahome.bluetooth;

import android.Manifest;
import android.app.*;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.content.pm.PackageManager;
import android.os.*;
import android.widget.*;
import java.util.*;
import java.text.SimpleDateFormat;

/** Read-only test screen. The team UI can use BluetoothManager directly. */
public final class StatusActivity extends Activity implements BluetoothListener {
    private BluetoothManager manager;
    private TextView status, log;
    private Button refresh;
    private final SimpleDateFormat clock = new SimpleDateFormat("HH:mm:ss", Locale.US);
    private final ArrayDeque<String> lines = new ArrayDeque<>();

    @Override protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        manager = new BluetoothManager(this);
        LinearLayout panel = new LinearLayout(this);
        panel.setOrientation(LinearLayout.VERTICAL);
        int pad = (int)(20 * getResources().getDisplayMetrics().density);
        panel.setPadding(pad, pad * 3, pad, pad * 2);
        TextView title = new TextView(this);
        title.setText("HC-05   /   Status test");
        title.setTextSize(24);
        panel.addView(title);
        status = new TextView(this);
        status.setText("Pair your HC-05 in Android Bluetooth settings first.");
        status.setPadding(0, pad, 0, pad);
        panel.addView(status);
        Button connect = new Button(this);
        connect.setText("Choose paired device");
        connect.setOnClickListener(v -> choose());
        panel.addView(connect);
        refresh = new Button(this);
        refresh.setText("Send STATUS?");
        refresh.setEnabled(false);
        refresh.setOnClickListener(v -> {
            if (manager.requestStatus()) startLog();
            else Toast.makeText(this, "Still waiting for the board", Toast.LENGTH_SHORT).show();
        });
        panel.addView(refresh);
        Button stop = new Button(this);
        stop.setText("Disconnect");
        stop.setOnClickListener(v -> manager.disconnect());
        panel.addView(stop);
        log = new TextView(this);
        log.setTypeface(android.graphics.Typeface.MONOSPACE);
        log.setTextSize(16);
        ScrollView scroll = new ScrollView(this);
        scroll.addView(log);
        panel.addView(scroll);
        setContentView(panel);
    }

    private void choose() {
        if (Build.VERSION.SDK_INT >= 31 && checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT)
                != PackageManager.PERMISSION_GRANTED) {
            requestPermissions(new String[]{Manifest.permission.BLUETOOTH_CONNECT}, 1);
            return;
        }
        try {
            BluetoothAdapter adapter = getSystemService(android.bluetooth.BluetoothManager.class).getAdapter();
            if (adapter == null || !adapter.isEnabled()) {
                onError("Turn on Bluetooth first.");
                return;
            }
            List<BluetoothDevice> devices = new ArrayList<>(adapter.getBondedDevices());
            if (devices.isEmpty()) { onError("Pair HC-05 in Settings first."); return; }
            String[] names = new String[devices.size()];
            for (int i = 0; i < names.length; i++) {
                BluetoothDevice device = devices.get(i);
                names[i] = device.getName() + "  " + device.getAddress();
            }
            new AlertDialog.Builder(this).setTitle("Select your HC-05")
                .setItems(names, (dialog, i) -> manager.connect(devices.get(i))).show();
        } catch (SecurityException e) { onError("Allow Nearby devices in Settings."); }
    }

    @Override public void onRequestPermissionsResult(int code, String[] permissions, int[] results) {
        super.onRequestPermissionsResult(code, permissions, results);
        if (code == 1 && results.length > 0 && results[0] == PackageManager.PERMISSION_GRANTED) choose();
        else onError("Nearby devices permission required.");
    }

    private void startLog() {
        lines.clear();
        lines.add("TX  STATUS?");
        log.setText(lines.getFirst());
    }
    @Override public void onConnectionChanged(State state) {
        status.setText(state.name());
        refresh.setEnabled(state == State.CONNECTED);
        if (state == State.CONNECTED) startLog();
        if (state == State.CONNECTING) log.setText("");
    }
    @Override public void onReply(Protocol.Reply reply, long time) {
        String entry = clock.format(new Date(time)) + "  " + reply.type + ":" + reply.value;
        // Keep the initial response visible while periodic temperature readings arrive.
        if (lines.size() < 7) lines.add(entry);
        else { lines.removeLast(); lines.add(entry); }
        log.setText(android.text.TextUtils.join("\n", lines));
    }
    @Override public void onError(String message) { status.setText(message); }
    @Override protected void onDestroy() { manager.close(); super.onDestroy(); }
}
