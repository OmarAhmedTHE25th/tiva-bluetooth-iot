package com.tivahome.bluetooth;

/** Text exchanged with the Tiva. Each command ends with one newline. */
public final class Protocol {
    private Protocol() {}

    public static String status() {
        return "STATUS?\n";
    }

    public static String lamp(boolean on) {
        return on ? "LAMP:1\n" : "LAMP:0\n";
    }

    public static String plug(boolean on) {
        return on ? "PLUG:1\n" : "PLUG:0\n";
    }

    public static String limit(int celsius) {
        // The Windows IAR parser accepts at most three digits plus a sign.
        if (celsius < -999 || celsius > 999) {
            throw new IllegalArgumentException("Limit must fit in three digits");
        }
        return "LIMIT:" + celsius + "\n";
    }

    public enum Type { LAMP, PLUG, DOOR, TEMP, ALARM, ACK, ERROR, UNKNOWN }

    public static final class Reply {
        public final Type type;
        public final String value;

        private Reply(Type type, String value) {
            this.type = type;
            this.value = value;
        }

        // Only a matching ACK confirms a pending lamp, plug or limit command.
        public boolean confirms(String command) {
            return type == Type.ACK && (value + "\n").equals(command);
        }
    }

    /** Pass one complete line from BufferedReader.readLine(), without CR/LF. */
    public static Reply parse(String line) {
        switch (line) {
            case "LAMP:0": case "LAMP:1":
                return new Reply(Type.LAMP, line.substring(5));
            case "PLUG:0": case "PLUG:1":
                return new Reply(Type.PLUG, line.substring(5));
            case "DOOR:OPEN": case "DOOR:CLOSED":
                return new Reply(Type.DOOR, line.substring(5));
            case "ALARM:0": case "ALARM:1":
                return new Reply(Type.ALARM, line.substring(6));
            default:
                if (line.matches("TEMP:-?[0-9]+[.][0-9]")) {
                    return new Reply(Type.TEMP, line.substring(5));
                }
                if (line.matches("ACK:((LAMP|PLUG):[01]|LIMIT:-?[0-9]{1,3})")) {
                    return new Reply(Type.ACK, line.substring(4));
                }
                if (line.startsWith("ERR:")) {
                    return new Reply(Type.ERROR, line.substring(4));
                }
                return new Reply(Type.UNKNOWN, line);
        }
    }
}
