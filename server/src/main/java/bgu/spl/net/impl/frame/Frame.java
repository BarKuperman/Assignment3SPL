package bgu.spl.net.impl.frame;

import java.util.Map;
import java.util.HashMap;

public class Frame {
    public String command;
    public Map<String, String> headers = new HashMap<>();
    public String body = "";

    public static Frame parse(String msg) {
        Frame frame = new Frame();
        String[] lines = msg.split("\n");
        int i = 0;
        
        // 1. Read Command
        if (i < lines.length) frame.command = lines[i++].trim();

        // 2. Read Headers
        while (i < lines.length && !lines[i].isEmpty()) {
            String[] parts = lines[i].split(":", 2);
            if (parts.length == 2) {
                frame.headers.put(parts[0], parts[1]);
            }
            i++;
        }
        
        // 3. Read Body (Skip the empty line after headers)
        StringBuilder bodyBuilder = new StringBuilder();
        i++; // Skip blank line
        while (i < lines.length) {
            bodyBuilder.append(lines[i]).append("\n");
            i++;
        }
        // Remove the NULL character at the very end if it exists
        frame.body = bodyBuilder.toString().replace("\u0000", ""); 
        return frame;
    }
}
