package bgu.spl.net.impl.stomp;

import bgu.spl.net.api.StompMessagingProtocol;
import bgu.spl.net.srv.Connections;
import bgu.spl.net.srv.ConnectionsImpl;

import java.util.Map;
import java.util.HashMap;
import bgu.spl.net.impl.frame.Frame;

public class StompMessagingProtocolImpl implements StompMessagingProtocol<Frame> {

    private int connectionId;
    private ConnectionsImpl connections;
    private boolean shouldTerminate = false;
    private boolean isLoggedIn = false;
    private String currentUser = null; // Store username after login
    
    // Map Subscription ID -> Topic Name (Needed for Unsubscribe)
    private Map<String, String> idToTopic = new HashMap<>(); 
    private Map<String, String> topicToId = new HashMap<>(); 

    @Override
    public void start(int connectionId, Connections<Frame> connections) {
        this.connectionId = connectionId;
        this.connections = (ConnectionsImpl) connections;
        this.connections.giveUserTopicToIdMap(connectionId, topicToId);
    }

    @Override
    public void process(Frame frame) {

        // 1. HANDLE CONNECT (The only command allowed before login)
        if (frame.command.equals("CONNECT")) {
            handleConnect(frame);
        } 
        
        // 2. FILTER: Enforce Login for all other commands
        else if (!isLoggedIn) {
            sendError(frame, "User not logged in", "You must CONNECT first.");
            shouldTerminate = true; // Close connection as per spec
        } 
        
        // 3. HANDLE AUTHENTICATED COMMANDS
        else {
            switch (frame.command) {
                case "SUBSCRIBE":
                    handleSubscribe(frame);
                    break;
                case "UNSUBSCRIBE":
                    handleUnsubscribe(frame);
                    break;
                case "SEND":
                    handleSend(frame);
                    break;
                case "DISCONNECT":
                    handleDisconnect(frame);
                    break;
                default:
                    sendError(frame, "Unknown Command", "The command " + frame.command + " is not recognized.");
            }
        }
    }

    public String getSubscriptionId(String topic) {
        return topicToId.get(topic);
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

        // Validate Headers [cite: 53-56]
        if (login == null || passcode == null) {
            sendError(frame, "Malformed Frame", "Missing login or passcode header.");
            shouldTerminate = true;
            return;
        }

        // TODO: Validate against your Database (User/Password check)
        
        // boolean success = Database.getInstance().validate(login, passcode);
        boolean success = true; // Mocking success for now

        if (success) {
            // Check if user is already logged in elsewhere if required
            isLoggedIn = true;
            currentUser = login;
            
            // Send CONNECTED Frame [cite: 66-67]
            // String response = "CONNECTED\n" +
            //                   "version:1.2\n" +
            //                   "\n";

            Frame responseFrame = new Frame();
            responseFrame.setCommand("CONNECTED");
            responseFrame.setBody("");
            responseFrame.addHeader("version", "1.2");
            connections.send(connectionId, responseFrame);
        } else {
            sendError(frame, "Login Failed", "Wrong password or username.");
            shouldTerminate = true;
        }
    }

    private void handleSubscribe(Frame frame) {
        String destination = frame.headers.get("destination");
        String subId = frame.headers.get("id"); // Client-generated ID [cite: 147]

        if (destination == null || subId == null) {
            sendError(frame, "Malformed Frame", "Missing destination or id header.");
            return;
        }

        // 1. Save locally to track ID -> Topic mapping
        idToTopic.put(subId, destination);
        topicToId.put(destination,subId);

        // 2. Register in Connections (You must have added this method!)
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

        // Unsubscribe in Connections
        connections.unsubscribe(destination, connectionId);

    }

    private void handleSend(Frame frame) {
        String destination = frame.headers.get("destination");

        if (destination == null) {
            sendError(frame, "Malformed Frame", "No destination header.");
            return;
        }
        
        // Verify user is subscribed to topic (Assignment requirement [cite: 140])
        // boolean isSubscribed = activeSubscriptions.containsValue(destination);
        // if (!isSubscribed) { sendError(...); return; }
        if(!topicToId.containsKey(destination)){
            sendError(frame, "Channel not found", "User not subscribed to channel.");
            return;
        }
        
        // Construct the MESSAGE frame to broadcast [cite: 89-93]
        // Note: You need a unique message-id. Use a static counter or UUID.
        // String msgFrame = "MESSAGE\n" +
        //                   "subscription:SUB_ID_PLACEHOLDER\n" + // ConnectionsImpl must fill this per user!
        //                   "message-id:" + System.currentTimeMillis() + "\n" +
        //                   "destination:" + destination + "\n" +
        //                   "\n" +
        //                   frame.body;
        Frame responsFrame = new Frame();
        responsFrame.setCommand("MESSAGE");
        responsFrame.addHeader("message-id", String.valueOf(System.currentTimeMillis()));
        responsFrame.addHeader("destination", destination);
        responsFrame.setBody(frame.body);
        // Broadcast to channel
        connections.send(destination, responsFrame);
    }

    private void handleDisconnect(Frame frame) {
        // Send Receipt first (Required for graceful shutdown [cite: 165])
        handleReceipt(frame);
        
        // Terminate
        shouldTerminate = true;
        isLoggedIn = false;
        
        // Connections.disconnect() is usually called by the Server loop when this returns true
    }

    private void handleReceipt(Frame frame) {
        String receiptId = frame.headers.get("receipt");
        if (receiptId != null) {
            // String receiptFrame = "RECEIPT\n" +
            //                       "receipt-id:" + receiptId + "\n" +
            //                       "\n";
            Frame receiptFrame = new Frame();
            receiptFrame.setCommand("RECEIPT");
            receiptFrame.setBody("");
            receiptFrame.addHeader("receipt-id", receiptId);
            connections.send(connectionId, receiptFrame);
        }
    }

    private void sendError(Frame causingFrame, String messageHeader, String descriptionBody) {
        // String errorFrame = "ERROR\n" +
        //                     "message:" + messageHeader + "\n";
        Frame errorFrame = new Frame();
        if (causingFrame.headers.containsKey("receipt")) {
            // errorFrame += "receipt-id:" + causingFrame.headers.get("receipt") + "\n";
            errorFrame.addHeader("receipt-id", causingFrame.headers.get("receipt"));
        }

        // errorFrame += "\n" +
        //               descriptionBody + "\n" +
        //               "The faulty message:\n" + 
        //               "-----\n" +
        //               causingFrame.command + "\n" +
        //               "-----\n";
        errorFrame.setCommand("ERROR");
        errorFrame.addHeader("message", messageHeader);
        errorFrame.setBody("The Message:\n-----\n" + causingFrame.toString() + "\n-----\n" + descriptionBody);
                      
        connections.send(connectionId, errorFrame);
    }
}