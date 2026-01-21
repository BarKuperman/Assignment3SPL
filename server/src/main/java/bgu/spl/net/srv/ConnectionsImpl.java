package bgu.spl.net.srv;

import java.util.List;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;

import bgu.spl.net.impl.frame.Frame;


public class ConnectionsImpl implements Connections<Frame> {
    
    private ConcurrentHashMap<Integer, ConnectionHandler<Frame>> connectionMap;
    private ConcurrentHashMap<String, Integer> userToIdMap;// username to connectionId that's connected
    private ConcurrentHashMap<String, List<Integer>> channelMap;
    private ConcurrentHashMap<Integer, Map<String, String>> userTopicToIdMap;

    public ConnectionsImpl() {
        this.connectionMap = new ConcurrentHashMap<>();
        this.channelMap = new ConcurrentHashMap<>();
        this.userTopicToIdMap = new ConcurrentHashMap<>();
        this.userToIdMap = new ConcurrentHashMap<>();
    }

    @Override
    public boolean send(int connectionId, Frame msg) {
        if (connectionMap.containsKey(connectionId)) {
            ConnectionHandler<Frame> handler = connectionMap.get(connectionId);
            if(handler != null){
                handler.send(msg);
                return true;
            }
        }
        return false;
    }

    @Override
    public void send(String channel, Frame msg) {

        List<Integer> connectionIds = channelMap.get(channel);

        for (Integer id : connectionIds) {
            Frame message = msg;
            message.addHeader("subscription", userTopicToIdMap.get(id).get(channel));
            send(id, message);
        }
    }

    public void subscribe(int connectionId, String channel) {
        channelMap.putIfAbsent(channel, new java.util.concurrent.CopyOnWriteArrayList<>());
        List<Integer> subscribers = channelMap.get(channel);
        subscribers.add(connectionId);
        System.out.println("Added connection " + connectionId + " to channel " + channel);

    }

    public void unsubscribe(String channel, int connectionId) {
        if (channelMap.containsKey(channel)) {
            List<Integer> subscribers = channelMap.get(channel);
            subscribers.remove(Integer.valueOf(connectionId));

            System.out.println("Removed connection " + connectionId + " from channel " + channel);
        }
    }

    @Override
    public boolean connect(int connectionId, ConnectionHandler<Frame> handler) {
        // TODO: Maybe check for existing connectionId and add error
        connectionMap.put(connectionId, handler);
        System.out.println("Connected new connection with id " + connectionId);
        return true;
    }

    @Override
    public void disconnect(int connectionId) {
        connectionMap.remove(connectionId);
        userToIdMap.values().remove(connectionId);
        userTopicToIdMap.remove(connectionId);
        channelMap.values().forEach(list -> list.remove(Integer.valueOf(connectionId)));
        System.out.println("Disconnected connection with id " + connectionId);
    }

    public void giveUserTopicToIdMap(int connectionId, Map<String, String> map) {
        userTopicToIdMap.put(connectionId, map);
    }

    public boolean isUserConnected(String username) {
        return userToIdMap.containsKey(username);
    }
    public void addUserToIdMap(String username, int connectionId) {
        userToIdMap.put(username, connectionId);
    }

    

}
