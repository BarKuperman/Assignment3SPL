package bgu.spl.net.impl.stomp;

import javax.xml.crypto.Data;

import bgu.spl.net.impl.data.Database;
import bgu.spl.net.impl.frame.Frame;
import bgu.spl.net.srv.Server;

public class StompServer {

    public static void main(String[] args) {
        System.out.println("StompServer main not implemented yet");

        int port = Integer.parseInt(args[0]);
        String serverType = args[1];

        System.out.println("Starting STOMP server on port " + port + " with server type " + serverType);

        if (serverType.equals("tpc")) {
            //start a blocking server
            Server<Frame> server = Server.threadPerClient(
                    port,
                    () -> new StompMessagingProtocolImpl(),
                    () -> new StompEncoderDecoder());
            server.serve();
        } else if (serverType.equals("reactor")) {
            //start a reactor server
            Server<Frame> server = Server.reactor(
                    3,
                    port,
                    () -> new StompMessagingProtocolImpl(),
                    () -> new StompEncoderDecoder());
            server.serve();
        }
        Database database = Database.getInstance();
        database.printReport();
    }
}
