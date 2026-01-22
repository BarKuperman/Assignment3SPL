package bgu.spl.net.impl.stomp;

import bgu.spl.net.api.StompMessagingProtocol;
import bgu.spl.net.srv.Connections;
import bgu.spl.net.srv.ConnectionsImpl;

import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;

import bgu.spl.net.impl.data.Database;
import bgu.spl.net.impl.data.LoginStatus;
import bgu.spl.net.impl.frame.Frame;

public class StompMessagingProtocolImpl implements StompMessagingProtocol<Frame> {

    private int connectionId;
    private ConnectionsImpl connections;
    private boolean shouldTerminate = false;
    private boolean isLoggedIn = false;
    private String currentUser = null; // Store username after login
    private Database database = Database.getInstance();
    
    private Map<String, String> idToTopic = new ConcurrentHashMap<>(); 
    private Map<String, String> topicToId = new ConcurrentHashMap<>(); 

    @Override
    public void start(int connectionId, Connections<Frame> connections) {
        this.connectionId = connectionId;
        this.connections = (ConnectionsImpl) connections;
        this.connections.giveUserTopicToIdMap(connectionId, topicToId);
    }

    @Override
    public void process(Frame frame) {

        if (frame.command.equals("CONNECT")) {
            handleConnect(frame);
        } 
        
        else if (!isLoggedIn) {
            sendError(frame, "User not logged in", "You must CONNECT first.");
            shouldTerminate = true; // Close connection as per spec
        } 
        else {
            switch (frame.command) {
                case "SUBSCRIBE":
                    handleSubscribe(frame);
                    handleReceipt(frame);
                    break;
                case "UNSUBSCRIBE":
                    handleUnsubscribe(frame);
                    handleReceipt(frame);
                    break;
                case "SEND":
                    handleSend(frame);
                    handleReceipt(frame);
                    break;
                case "DISCONNECT":
                    handleDisconnect(frame);
                    //handleReceipt(frame);// handled inside handleDisconnect
                    break;
                default:
                    sendError(frame, "Unknown Command", "The command " + frame.command + " is not recognized.");
            }
        }
    }

    @Override
    public boolean shouldTerminate() {
        return shouldTerminate;
    }

    // --- Command Handlers ---

    private void handleConnect(Frame frame) {
        String login = frame.headers.get("login");
        String passcode = frame.headers.get("passcode");
        String acceptVersion = frame.headers.get("accept-version");

        if (login == null || passcode == null) {
            sendError(frame, "Malformed Frame", "Missing login or passcode header.");
            shouldTerminate = true;
            return;
        }

        LoginStatus status = database.login(connectionId, login, passcode);
        if(status == LoginStatus.CLIENT_ALREADY_CONNECTED){
            sendError(frame, "The client is already logged in, log out before trying again", "This user is already logged in from another connection.");
            shouldTerminate = true;
            return;
        }
        if (status == LoginStatus.ALREADY_LOGGED_IN) {
            sendError(frame, "User already logged in", "User is already logged in from another client.");
            shouldTerminate = true;
            return;
        }
        if (status == LoginStatus.WRONG_PASSWORD) {
            sendError(frame, "Wrong password", "Login failed: Wrong password");
            shouldTerminate = true;
            return;
        }
        if (status == LoginStatus.ADDED_NEW_USER || status == LoginStatus.LOGGED_IN_SUCCESSFULLY) {
            isLoggedIn = true;
            currentUser = login;
            connections.addUserToIdMap(login, connectionId);

            Frame responseFrame = new Frame();
            responseFrame.setCommand("CONNECTED");
            responseFrame.setBody("");
            responseFrame.addHeader("version", "1.2");
            connections.send(connectionId, responseFrame);
        }
    }

    private void handleSubscribe(Frame frame) {
        String destination = frame.headers.get("destination");
        String subId = frame.headers.get("id");

        if (destination == null || subId == null) {
            sendError(frame, "Malformed Frame", "Missing destination or id header.");
            return;
        }

        idToTopic.put(subId, destination);
        topicToId.put(destination,subId);

        connections.subscribe(connectionId, destination);
        connections.giveUserTopicToIdMap(connectionId, topicToId);
    }
    

    private void handleUnsubscribe(Frame frame) {
        String subId = frame.headers.get("id");

        if (subId == null || !idToTopic.containsKey(subId)) {
            sendError(frame, "Malformed Frame", "Missing id or subscription not found.");
            return;
        }

        String destination = idToTopic.remove(subId);
        topicToId.remove(destination);

        connections.unsubscribe(destination, connectionId);

    }

    private void handleSend(Frame frame) {
        String destination = frame.headers.get("destination");
        String fileLocation = frame.headers.get("file location");

        if (destination == null) {
            sendError(frame, "Malformed Frame", "No destination header.");
            return;
        }
        if (fileLocation == null) {
            sendError(frame, "Malformed Frame", "No file location header.");
            return;
        }
        if(!topicToId.containsKey(destination)){
            sendError(frame, "Channel not found", "User not subscribed to channel.");
            return;
        }

        database.trackFileUpload(currentUser, fileLocation, destination);
        
        
        Frame responsFrame = new Frame();
        responsFrame.setCommand("MESSAGE");
        responsFrame.addHeader("message-id", String.valueOf(System.currentTimeMillis()));
        responsFrame.addHeader("destination", destination);
        responsFrame.setBody(frame.body);
        // Broadcast to channel
        connections.send(destination, responsFrame);
    }

    private void handleDisconnect(Frame frame) {
        
        handleReceipt(frame);
        database.logout(connectionId);
        connections.disconnect(connectionId);
        isLoggedIn = false;
        shouldTerminate = true;
    }

    private void handleReceipt(Frame frame) {
        String receiptId = frame.headers.get("receipt");
        if (receiptId != null) {

            Frame receiptFrame = new Frame();
            receiptFrame.setCommand("RECEIPT");
            receiptFrame.setBody("");
            receiptFrame.addHeader("receipt-id", receiptId);
            connections.send(connectionId, receiptFrame);
        }
    }

    private void sendError(Frame causingFrame, String messageHeader, String descriptionBody) {

        Frame errorFrame = new Frame();
        if (causingFrame.headers.containsKey("receipt")) {
            errorFrame.addHeader("receipt-id", causingFrame.headers.get("receipt"));
        }

        errorFrame.setCommand("ERROR");
        errorFrame.addHeader("message", messageHeader);
        errorFrame.setBody("The Message:\n-----\n" + causingFrame.toString() + "\n-----\n" + descriptionBody);
        connections.send(connectionId, errorFrame);

        database.logout(connectionId);
        connections.disconnect(connectionId);
        isLoggedIn = false;
        shouldTerminate = true;
    }
}