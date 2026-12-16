# CSE322 · Android Bluetooth module

**Rodina Mohamed — phone-side Bluetooth communication and message handling**

This Java module connects the Android app to a paired HC-05 over Bluetooth Classic. It sends commands to the Tiva and delivers parsed replies to the app's UI.

## My contribution

| File | What I implemented |
| --- | --- |
| [BluetoothManager.java](app/src/main/java/com/tivahome/bluetooth/BluetoothManager.java) | Opens the serial connection, requests status, assembles lines across Bluetooth reads and handles timeouts, disconnects and reconnects. |
| [Protocol.java](app/src/main/java/com/tivahome/bluetooth/Protocol.java) | Formats newline-terminated commands, parses board messages and matches acknowledgements to pending commands. |
| [BluetoothListener.java](app/src/main/java/com/tivahome/bluetooth/BluetoothListener.java) | Gives the UI connection updates, errors and replies with phone timestamps for the door log. |
| [StatusActivity.java](app/src/main/java/com/tivahome/bluetooth/StatusActivity.java) | Provides a read-only test screen with Android permission handling, paired-device selection and a status log. |

For example, calling `setLamp(true)` queues `LAMP:1` followed by a newline. The UI should wait for `ACK:LAMP:1` before showing success. A status request works differently. The board sends five separate lines, one for each field.

## Verification

- **Passed locally** — [Protocol tests](tests/ProtocolTest.java) cover command formatting, status parsing, malformed replies and acknowledgement matching.
- **Passed with a simulated board** — [Connection tests](tests/ConnectionTest.java) cover split and combined messages, a mismatched acknowledgement, connection loss, reconnection and a missing response.
- **Pending** — Verify the round trip on an Android phone with the team's HC-05 and integrate the module with the final controls, alerts and door history.

## First physical test

1. Pair the HC-05 in Android Bluetooth settings. Close any terminal app using it.
2. Open Tiva Link Test, tap Choose paired device, allow Nearby devices if prompted, then select the team's HC-05.
3. The connection queues STATUS? followed by LF. Check for LAMP, PLUG, DOOR, TEMP and ALARM in order. The TX label appears when the app queues the request. Look for all five replies to confirm the round trip. Temperature alone is inconclusive because the board streams it every second.
4. Tap Send STATUS? again and record the response, then disconnect and reconnect. Capture the five lines and the changing temperature for the demo. The screen keeps the first five received lines and the latest update. Rotation closes the connection.

## Integrating with the app

Copy the three Java files BluetoothManager, BluetoothListener and Protocol into the same package. Merge the Bluetooth permissions from the manifest. StatusActivity demonstrates runtime permission handling and paired device selection. Leave out the test launcher when integrating.

Implement BluetoothListener and create one BluetoothManager with that listener. Call connect(device) after pairing. The manager opens Bluetooth Classic SPP, queues a status request, and delivers individual replies on the main thread. Call disconnect() to end the session, connect(device) to retry and close() on destruction.

Only one request may be outstanding. A false return from setLamp, setPlug, setLimit or requestStatus means busy or disconnected. For an accepted command, store its Protocol command string and wait for reply.confirms(command) before showing success. Clear pending UI on ERR or disconnect. After five seconds without the expected reply the manager closes the connection. Reconnect to refresh before retrying.

Use the first door reading per connection as a baseline. Log each subsequent transition with receivedAtMillis from the phone and ignore duplicate snapshots. The screen owner persists history and handles alerts. The diagnostic screen does not implement those features.

## Reproduce on Linux

Use JDK 17 and set ANDROID_HOME to the SDK with platform 35. Run
`bash check.sh` for the parser and simulated serial tests. With Android build tools 35.0.0 and zip installed, run `bash check.sh apk` for a test APK. Each build generates a temporary test key, so uninstall an older test build before installing a separately signed version.

Tests cover simulated input and output. Physical pairing, the installed firmware and the final UI still need device testing.
