package bgu.spl.net.impl.frame;

import java.util.Map;
import java.util.HashMap;

public class Frame {
    public String command;
    public Map<String, String> headers = new HashMap<>();
    public String body = "";

    public Frame() {
    }

    public Frame(String command, Map<String, String> headers, String body) {
        this.command = command;
        this.headers = headers;
        this.body = body;
    }

    public static Frame parse(String msg) {
        Frame frame = new Frame();
        String[] lines = msg.split("\n");
        int i = 0;

        // Read Command
        if (i < lines.length)
            frame.command = lines[i++].trim();

        // Read Headers by splitting ":"
        while (i < lines.length && !lines[i].isEmpty()) {
            String[] parts = lines[i].split(":", 2);
            if (parts.length == 2) {
                frame.headers.put(parts[0], parts[1]);
            }
            i++;
        }

        // Read Body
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

    public void setCommand(String command) {
        this.command = command;
    }

    public void setBody(String body) {
        this.body = body;
    }

    public void addHeader(String key, String value) {
        headers.put(key, value);
    }

    @Override
    public String toString() {
        StringBuilder sb = new StringBuilder();
        sb.append(command).append("\n");
        for (Map.Entry<String, String> entry : headers.entrySet()) {
            sb.append(entry.getKey()).append(":").append(entry.getValue()).append("\n");
        }
        sb.append("\n");
        sb.append(body);
        return sb.toString();
    }

    public Frame clone() {
        return new Frame(this.command, new HashMap<>(this.headers), this.body);
    }
}