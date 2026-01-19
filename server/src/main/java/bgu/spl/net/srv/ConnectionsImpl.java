package bgu.spl.net.srv;

import java.util.List;
import java.util.concurrent.ConcurrentHashMap;

import bgu.spl.net.impl.frame.Frame;

import java.util.Map;

public class ConnectionsImpl implements Connections<Frame> {
    
    private ConcurrentHashMap<Integer, ConnectionHandler<Frame>> connectionMap;
    private ConcurrentHashMap<String, List<Integer>> channelMap;
    private ConcurrentHashMap<Integer, Map<String, String>> userTopicToIdMap;

    public ConnectionsImpl() {
        this.connectionMap = new ConcurrentHashMap<>();
        this.channelMap = new ConcurrentHashMap<>();
        this.userTopicToIdMap = new ConcurrentHashMap<>();
    }

    @Override
    public boolean send(int connectionId, Frame msg) {
        if (connectionMap.containsKey(connectionId)) {
            connectionMap.get(connectionId).send(msg);
            return true;
        }
        return false;
    }

    @Override
    public void send(String channel, Frame msg) {

        // if (msg instanceof String && msg != null) {
        // String messageStr = (String) msg;
        // if (channelMap.containsKey(channel)) {
        // List<Integer> connectionIds = channelMap.get(channel);
        // for (Integer id : connectionIds) {
        // send(id, messageStr.replace("SUB_ID_PLACEHOLDER",
        // userTopicToIdMap.get(id).get(channel)));
        // }
        // }
        // }
        List<Integer> connectionIds = channelMap.get(channel);

        for (Integer id : connectionIds) {
            Frame message = msg;
            message.addHeader("subscription", userTopicToIdMap.get(id).get(channel));
            send(id, message);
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
    public boolean connect(int connectionId, ConnectionHandler<Frame> handler) {
        // TODO: Maybe check for existing connectionId and add error
        connectionMap.put(connectionId, handler);
        return true;
    }

    @Override
    public void disconnect(int connectionId) {
        connectionMap.remove(connectionId);
        userTopicToIdMap.remove(connectionId);
    }

    public void giveUserTopicToIdMap(int connectionId, Map<String, String> map) {
        userTopicToIdMap.put(connectionId, map);
    }

    

}
