package bgu.spl.net.srv;

import java.util.List;
import java.util.concurrent.ConcurrentHashMap;
import java.util.Map;

public class ConnectionsImpl<T> implements Connections<T> {
    
    private ConcurrentHashMap<Integer, ConnectionHandler<T>> connectionMap;
    private ConcurrentHashMap<String, List<Integer>> channelMap;
    private ConcurrentHashMap<Integer, Map<String, String>> userTopicToIdMap;

    public ConnectionsImpl() {
        this.connectionMap = new ConcurrentHashMap<>();
        this.channelMap = new ConcurrentHashMap<>();
        this.userTopicToIdMap = new ConcurrentHashMap<>();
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
        if (msg instanceof String && msg != null) {
            String messageStr = (String) msg;
            if (channelMap.containsKey(channel)) {
                List<Integer> connectionIds = channelMap.get(channel);
                for (Integer id : connectionIds) {
                    send(id, messageStr.replace("SUB_ID_PLACEHOLDER", userTopicToIdMap.get(id).get(channel)));
                }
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

    @Override
    public boolean connect(int connectionId, ConnectionHandler<T> handler) {
        // TODO: Maybe check for existing connectionId and add error
        connectionMap.put(connectionId, handler);
        return true;
    }

    @Override
    public void disconnect(int connectionId) {
        connectionMap.remove(connectionId);
    }

    public List<Integer> getSubscribers(String channel) {
        return channelMap.get(channel);
    }

    public void giveUserTopicToIdMap(int connectionId, Map<String, String> map) {
        userTopicToIdMap.put(connectionId, map);
    }

    

}
