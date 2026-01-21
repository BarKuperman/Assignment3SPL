#pragma once
#include <string>
#include <vector>
#include <map>
#include "../include/ConnectionHandler.h"
#include "../include/event.h"


struct ServerFrame {
    std::string command;
    std::map<std::string, std::string> headers;
    std::string body;
};

// TODO: Handles the conversion from User Input -> STOMP Frame String
class StompProtocol {
private:
    int subscriptionIdCounter;
    int receiptIdCounter;

    std::string currentUser; 
    int disconnectId = -1;
    
    // Key: Topic Name (e.g., "sci-fi") -> Value: Subscription ID (e.g., 78)
    std::map<std::string, int> topicToSubId; 
    std::map<std::string, names_and_events> gamesEvents; // For tracking receipts

public:
    StompProtocol();
    
    // Returns the raw string to send, or "" if input is invalid
    std::string processInput(const std::string& line);

    bool processServerFrame(const std::string& frameStr);

    void clear();

private:
    // Helper builders
    std::string buildConnect(const std::vector<std::string>& args);
    std::string buildSubscribe(const std::vector<std::string>& args);
    std::string buildUnsubscribe(const std::vector<std::string>& args);
    std::string buildSend(const std::vector<std::string>& args); 
    std::string buildDisconnect();
    std::string buildSummary(const std::vector<std::string>& args);
};
