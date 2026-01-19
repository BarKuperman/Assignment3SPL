package bgu.spl.net.impl.stomp;

import bgu.spl.net.api.MessageEncoderDecoder;
import bgu.spl.net.impl.frame.Frame;

public class StompEncoderDecoder implements MessageEncoderDecoder<Frame> {
    private StringBuilder sb = new StringBuilder();

    @Override
    public Frame decodeNextByte(byte nextByte) {
        if (nextByte == '\u0000') { // NULL character indicates end of frame
            String frame = sb.toString();
            sb.setLength(0); // reset the StringBuilder for the next frame
            Frame frameObj = Frame.parse(frame);
            return frameObj;
        } else {
            sb.append((char) nextByte);
            return null; // frame not complete yet
        }
    }

    @Override
    public byte[] encode(Frame message) {
        String framedMessage = message.toString() + '\u0000'; // Append NULL character to indicate end of frame
        return framedMessage.getBytes();
    }
}