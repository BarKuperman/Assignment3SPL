package bgu.spl.net.impl.stomp;

import bgu.spl.net.srv.Connections;

public class StompMessagingProtocolImpl implements bgu.spl.net.api.StompMessagingProtocol<String> {

    private Connections<String> connections;
    private int connectionId;
    @Override
    public void start(int connectionId, Connections<String> connections) {
        this.connectionId = connectionId;
        this.connections = connections;
        
    }
    
    @Override
    public void process(String message) {
        
    }

    @Override
    public boolean shouldTerminate() {
        
    }

}
