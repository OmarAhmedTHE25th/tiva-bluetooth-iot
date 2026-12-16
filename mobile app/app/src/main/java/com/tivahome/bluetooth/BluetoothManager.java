package com.tivahome.bluetooth;

import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothSocket;
import android.os.Handler;
import android.os.Looper;
import java.io.*;
import java.util.UUID;
import java.util.concurrent.*;
import static java.nio.charset.StandardCharsets.US_ASCII;
import static com.tivahome.bluetooth.BluetoothListener.State.*;

/** One paired HC-05 per manager. Call close() when the owning screen is destroyed. */
public final class BluetoothManager implements Closeable {
    private static final UUID SPP = UUID.fromString("00001101-0000-1000-8000-00805F9B34FB");
    private final BluetoothListener listener;
    private final Executor ui;
    private final ExecutorService io = Executors.newCachedThreadPool();
    private final ScheduledExecutorService timer = Executors.newSingleThreadScheduledExecutor();
    private final long replyTimeoutMs;
    private Session current;
    private boolean closed;
    private long generation;

    public BluetoothManager(BluetoothListener listener) {
        this(listener, new Handler(Looper.getMainLooper())::post, 5000);
    }

    BluetoothManager(BluetoothListener listener, Executor ui, long timeout) {
        this.listener = listener;
        this.ui = ui;
        replyTimeoutMs = timeout;
    }

    interface Link extends Closeable {
        void open() throws IOException;
        InputStream input() throws IOException;
        OutputStream output() throws IOException;
    }

    /** Caller selects a paired device and grants BLUETOOTH_CONNECT before connecting. */
    public void connect(BluetoothDevice device) {
        connect(new Link() {
            private BluetoothSocket socket;
            private boolean cancelled;

            public void open() throws IOException {
                synchronized (this) {
                    if (cancelled) throw new IOException("Cancelled");
                    socket = device.createRfcommSocketToServiceRecord(SPP);
                }
                socket.connect();
            }
            public InputStream input() throws IOException { return socket.getInputStream(); }
            public OutputStream output() throws IOException { return socket.getOutputStream(); }
            public synchronized void close() throws IOException {
                cancelled = true;
                if (socket != null) socket.close();
            }
        });
    }

    private static final class Session {
        final Link link;
        OutputStream out;
        String pending;
        long requestId;
        int statusIndex;
        ScheduledFuture<?> deadline;
        Session(Link link) { this.link = link; }
    }

    // Suppress callbacks queued by a previous connection after a reconnect.
    private void post(Runnable action) {
        long id = generation;
        ui.execute(() -> {
            synchronized (BluetoothManager.this) {
                if (closed || generation != id) return;
            }
            action.run();
        });
    }

    synchronized void connect(Link link) {
        if (closed) throw new IllegalStateException("Manager closed");
        disconnect();
        generation++;
        Session s = new Session(link);
        current = s;
        s.deadline = timer.schedule(() -> {
            synchronized (BluetoothManager.this) {
                if (s.out == null) fail(s, "Connection timed out");
            }
        }, 20, TimeUnit.SECONDS);
        io.execute(() -> read(s));
        post(() -> listener.onConnectionChanged(CONNECTING));
    }

    private void read(Session s) {
        try {
            s.link.open();
            InputStream in = new BufferedInputStream(s.link.input());
            OutputStream out = s.link.output();
            synchronized (this) {
                if (current != s) return;
                s.deadline.cancel(false);
                s.out = out;
                requestStatus();
                post(() -> listener.onConnectionChanged(CONNECTED));
            }
            // A Bluetooth read can split a message or contain several messages.
            StringBuilder line = new StringBuilder();
            for (int b; (b = in.read()) != -1;) {
                if (b == '\n') {
                    receive(s, Protocol.parse(line.toString()), System.currentTimeMillis());
                    line.setLength(0);
                } else if (b != '\r') {
                    if (line.length() >= 128) throw new IOException("Oversized board message");
                    line.append((char)b);
                }
            }
            fail(s, "Board disconnected");
        } catch (IOException | SecurityException e) {
            fail(s, "Bluetooth read/connect failed: " + e.getMessage());
        }
    }

    public boolean requestStatus() { return send(Protocol.status()); }
    public boolean setLamp(boolean on) { return send(Protocol.lamp(on)); }
    public boolean setPlug(boolean on) { return send(Protocol.plug(on)); }
    public boolean setLimit(int celsius) { return send(Protocol.limit(celsius)); }

    /** True means queued. Wait for the matching reply before updating the UI. */
    private synchronized boolean send(String command) {
        Session s = current;
        if (s == null || s.out == null || s.pending != null) return false;
        s.pending = command;
        s.statusIndex = 0;
        long request = ++s.requestId;
        s.deadline = timer.schedule(() -> {
            synchronized (BluetoothManager.this) {
                if (s.pending != null && request == s.requestId)
                    fail(s, "No full reply to " + command.trim() + ". Reconnect to refresh.");
            }
        }, replyTimeoutMs, TimeUnit.MILLISECONDS);
        io.execute(() -> {
            try {
                s.out.write(command.getBytes(US_ASCII));
                s.out.flush();
            } catch (IOException | SecurityException e) {
                fail(s, "Bluetooth write failed: " + e.getMessage());
            }
        });
        return true;
    }

    private static final Protocol.Type[] STATUS = { Protocol.Type.LAMP, Protocol.Type.PLUG,
        Protocol.Type.DOOR, Protocol.Type.TEMP, Protocol.Type.ALARM };

    private synchronized void receive(Session s, Protocol.Reply reply, long timestamp) {
        if (s != current) return;
        if (s.pending != null) {
            boolean done = reply.confirms(s.pending);
            if (s.pending.equals(Protocol.status()) && reply.type == STATUS[s.statusIndex])
                done = ++s.statusIndex == STATUS.length;
            if (done || reply.type == Protocol.Type.ERROR) {
                s.deadline.cancel(false);
                s.pending = null;
            }
        }
        post(() -> listener.onReply(reply, timestamp));
    }

    private synchronized void fail(Session s, String reason) {
        if (current != s) return;
        disconnect();
        post(() -> listener.onError(reason));
    }

    public synchronized void disconnect() {
        Session s = current;
        if (s == null) return;
        current = null;
        generation++;
        s.deadline.cancel(false);
        io.execute(() -> {
            try { s.link.close(); } catch (IOException | SecurityException ignored) {}
        });
        post(() -> listener.onConnectionChanged(DISCONNECTED));
    }

    @Override public synchronized void close() {
        closed = true;
        disconnect();
        timer.shutdownNow();
        io.shutdown();
    }
}
