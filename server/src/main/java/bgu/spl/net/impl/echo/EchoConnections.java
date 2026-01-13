package bgu.spl.net.impl.echo;

import java.util.logging.Handler;

import bgu.spl.net.srv.ConnectionHandler;
import bgu.spl.net.srv.Connections;

public class EchoConnections<T> implements Connections<T> {
    ConnectionHandler<T> handler;
    public EchoConnections(ConnectionHandler<T> handler) {
        this.handler = handler;
    }
    @Override
    public boolean send(int connectionId, T msg) {
        handler.send(msg);
        return true;
    }
    @Override
    public void send(String channel, T msg) {
        // TODO Auto-generated method stub
        throw new UnsupportedOperationException("Unimplemented method 'send'");
    }
    @Override
    public void disconnect(int connectionId) {
        // TODO Auto-generated method stub
        throw new UnsupportedOperationException("Unimplemented method 'disconnect'");
    }
}
