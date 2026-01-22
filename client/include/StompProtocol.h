#pragma once
#include <string>
#include <vector>
#include <map>
#include "../include/ConnectionHandler.h"
#include "../include/event.h"
#include <mutex>


struct ServerFrame {
    std::string command;
    std::map<std::string, std::string> headers;
    std::string body;
};

class StompProtocol {
private:
    int subscriptionIdCounter;
    int receiptIdCounter;

    std::string currentUser; 
    int disconnectId;
    
    std::map<std::string, int> topicToSubId; 
    std::map<std::string, names_and_events> gamesEvents; 
    std::map<std::string, std::map<std::string, std::string>> topicsHalftimeState;

    std::mutex protocolMutex;

public:
    StompProtocol();
    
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
