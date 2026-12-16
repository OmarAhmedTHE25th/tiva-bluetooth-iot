import com.tivahome.bluetooth.Protocol;
import static com.tivahome.bluetooth.Protocol.*;
import java.io.BufferedReader;
import java.io.StringReader;

public class ProtocolTest {
    private static void check(boolean ok) {
        if (!ok) throw new AssertionError();
    }

    public static void main(String[] args) throws Exception {
        check(status().equals("STATUS?\n"));
        check(lamp(true).equals("LAMP:1\n") && lamp(false).equals("LAMP:0\n"));
        check(plug(true).equals("PLUG:1\n") && plug(false).equals("PLUG:0\n"));
        check(limit(30).equals("LIMIT:30\n"));
        try {
            limit(1000);
            throw new AssertionError();
        } catch (IllegalArgumentException expected) {}

        BufferedReader input = new BufferedReader(new StringReader(
            "LAMP:1\nPLUG:0\r\nDOOR:CLOSED\nTEMP:24.5\nALARM:0\n"));
        Type[] types = {Type.LAMP, Type.PLUG, Type.DOOR, Type.TEMP, Type.ALARM};
        String[] values = {"1", "0", "CLOSED", "24.5", "0"};
        for (int i = 0; i < types.length; i++) {
            Protocol.Reply reply = parse(input.readLine());
            check(reply.type == types[i] && reply.value.equals(values[i]));
            System.out.println(reply.type + " = " + reply.value);
        }
        check(parse("ACK:LAMP:1").confirms(lamp(true)));
        check(!parse("ACK:LAMP:0").confirms(lamp(true)));
        check(!parse("LAMP:1").confirms(lamp(true)));
        check(parse("ACK:PLUG:0").confirms(plug(false)));
        check(parse("ACK:LIMIT:-5").confirms(limit(-5)));
        check(parse("ERR:PING").type == Type.ERROR);
        for (String bad : new String[]{"", "DOOR:2", "TEMP:abc", "ALARM:2", "ACK:LAMP:7"}) {
            check(parse(bad).type == Type.UNKNOWN);
        }
        System.out.println("Protocol tests passed");
    }
}
