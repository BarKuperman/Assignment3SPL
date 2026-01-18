package bgu.spl.net.impl.stomp;

import bgu.spl.net.api.MessageEncoderDecoder;

public class StompEncoderDecoder implements MessageEncoderDecoder<String> {
    private StringBuilder sb = new StringBuilder();

    @Override
    public String decodeNextByte(byte nextByte) {
        if (nextByte == '\u0000') { // NULL character indicates end of frame
            String frame = sb.toString();
            sb.setLength(0); // reset the StringBuilder for the next frame
            return frame;
        } else {
            sb.append((char) nextByte);
            return null; // frame not complete yet
        }
    }

    @Override
    public byte[] encode(String message) {
        String framedMessage = message + '\u0000'; // Append NULL character to indicate end of frame
        return framedMessage.getBytes();
    }
}