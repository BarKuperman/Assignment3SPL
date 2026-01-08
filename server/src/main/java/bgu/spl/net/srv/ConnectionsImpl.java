package bgu.spl.net.srv;

import java.util.List;
import java.util.concurrent.ConcurrentHashMap;

public class ConnectionsImpl<T> implements Connections<T> {
    
    private ConcurrentHashMap<Integer, ConnectionHandler<T>> connectionMap;
    private ConcurrentHashMap<String, List<Integer>> channelMap;

    public ConnectionsImpl() {
        this.connectionMap = new ConcurrentHashMap<>();
        this.channelMap = new ConcurrentHashMap<>();
    }

    @Override
    public boolean send(int connectionId, T msg) {
        if (connectionMap.containsKey(connectionId)) {
            connectionMap.get(connectionId).send(msg);
            return true;
        }
        return false;
    }

    @Override
    public void send(String channel, T msg) {
        // TODO Auto-generated method stub
        if (channelMap.containsKey(channel)) {
            List<Integer> connectionIds = channelMap.get(channel);
            for (Integer id : connectionIds) {
                send(id, msg);
            }
        }
    }

    public void subscribe(int connectionId, String channel) {
        if (channelMap.containsKey(channel)) {
            List<Integer> subscribers = channelMap.get(channel);
            subscribers.add(connectionId);
        }
    }

    public void unsubscribe(String channel, int connectionId) {
        if (channelMap.containsKey(channel)) {
            List<Integer> subscribers = channelMap.get(channel);
            subscribers.remove(Integer.valueOf(connectionId));
        }
    }

    
    public void connect(int connectionId, ConnectionHandler<T> handler) {
        // TODO: Maybe check for existing connectionId and add error
        connectionMap.put(connectionId, handler);
    }

    @Override
    public void disconnect(int connectionId) {
        connectionMap.remove(connectionId);
    }

}
