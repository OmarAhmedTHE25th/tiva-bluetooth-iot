package com.tivahome.bluetooth;

/** Implement this interface in the app. BluetoothManager must deliver callbacks on the UI thread. */
public interface BluetoothListener {
    enum State { CONNECTING, CONNECTED, DISCONNECTED }

    void onConnectionChanged(State state);

    /**
     * One complete board message, timestamped on the phone when received.
     * For door history, use the first state as a baseline and log only changes.
     * A repeated STATUS? snapshot does not mean the door moved.
     */
    void onReply(Protocol.Reply reply, long receivedAtMillis);

    /** Local connection, read, write or timeout failure. Board ERR lines use onReply. */
    void onError(String message);
}
