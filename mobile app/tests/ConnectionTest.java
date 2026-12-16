package com.tivahome.bluetooth;

import java.io.*;
import java.util.concurrent.*;
import static java.nio.charset.StandardCharsets.US_ASCII;

public class ConnectionTest implements BluetoothListener {
    static class Board implements BluetoothManager.Link {
        final PipedInputStream in = new PipedInputStream();
        final PipedOutputStream tx = new PipedOutputStream();
        final BlockingQueue<String> commands = new LinkedBlockingQueue<>();
        public void open() throws IOException { tx.connect(in); }
        public InputStream input() { return in; }
        public OutputStream output() {
            return new ByteArrayOutputStream() {
                public void flush() {
                    commands.add(new String(toByteArray(), US_ASCII));
                    reset();
                }
            };
        }
        void reply(String text) throws IOException { tx.write(text.getBytes(US_ASCII)); tx.flush(); }
        public void close() throws IOException { tx.close(); in.close(); }
    }

    final BlockingQueue<String> events = new LinkedBlockingQueue<>();
    public void onConnectionChanged(State s) { events.add(s.name()); }
    public void onReply(Protocol.Reply r, long ms) {
        if (ms > 0) events.add(r.type + ":" + r.value);
    }
    public void onError(String message) { events.add(message); }
    static void check(boolean ok) { if (!ok) throw new AssertionError(); }
    static void expect(BlockingQueue<String> q, String... wanted) throws Exception {
        for (String s : wanted) {
            String actual = q.poll(3, TimeUnit.SECONDS);
            if (!s.equals(actual)) throw new AssertionError(s + " expected, got " + actual);
        }
    }
    public static void main(String[] args) throws Exception { new ConnectionTest().run(); }
    void run() throws Exception {
        try (BluetoothManager manager = new BluetoothManager(this, Runnable::run, 1000)) {
            Board board = new Board();
            manager.connect(board);
            expect(events, "CONNECTING", "CONNECTED");
            expect(board.commands, "STATUS?\n");
            board.reply("TEMP:21.0\nLA");
            expect(events, "TEMP:21.0");
            check(!manager.setPlug(true));
            board.reply("MP:1\r\nPLUG:0\nDOOR:OPEN\nTEMP:24.5\nALARM:0\n");
            expect(events, "LAMP:1", "PLUG:0", "DOOR:OPEN", "TEMP:24.5", "ALARM:0");
            check(manager.setLamp(false));
            expect(board.commands, "LAMP:0\n");
            board.reply("ACK:LAMP:1\n");
            expect(events, "ACK:LAMP:1");
            check(!manager.setLimit(25));
            board.reply("ACK:LAMP:0\n");
            expect(events, "ACK:LAMP:0");
            check(manager.setLimit(25));
            expect(board.commands, "LIMIT:25\n");
            board.tx.close();
            expect(events, "DISCONNECTED", "Board disconnected");
            check(!manager.setPlug(false));
            Board silent = new Board();
            manager.connect(silent);
            expect(events, "CONNECTING", "CONNECTED");
            expect(silent.commands, "STATUS?\n");
            expect(events, "DISCONNECTED", "No full reply to STATUS?. Reconnect to refresh.");
            System.out.println("Simulated connection tests passed");
        }
    }
}
