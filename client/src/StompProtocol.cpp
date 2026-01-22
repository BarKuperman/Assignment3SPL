#include "../include/StompProtocol.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include "../include/StompEncoderDecoder.h"

StompProtocol::StompProtocol() : 
    subscriptionIdCounter(0), 
    receiptIdCounter(0), 
    currentUser(""),    
    disconnectId(-1),     
    topicToSubId(), 
    gamesEvents(),
    topicsHalftimeState(), 
    protocolMutex()        
{}
std::string StompProtocol::processInput(const std::string& line) {
    std::stringstream ss(line);
    std::string command;
    ss >> command;

    std::vector<std::string> args;
    std::string arg;
    while (ss >> arg) {
        args.push_back(arg);
    }

    if (command == "login") {
        return buildConnect(args);
    } 
    else if (command == "join") {
        return buildSubscribe(args);
    } 
    else if (command == "exit") {
        return buildUnsubscribe(args);
    } 
    else if (command == "report") {
        return buildSend(args);
    } 
    else if (command == "logout") {
        return buildDisconnect();
    }
    else if (command == "summary")
    {
        if (args.size() < 3)
        {
            std::cout << "Error: summary command requires: game_name user_name file_name" << std::endl;
            return "";
        }
        std::string summary = buildSummary(args);
        std::ofstream outFile(args[2] + ".txt");
        if (outFile.is_open())
        {
            outFile << summary;
            outFile.close();
        }
        return summary;
    }

    return ""; 
}

std::string StompProtocol::buildConnect(const std::vector<std::string>& args) {
    if (args.size() < 3) return ""; 

    std::string hostport = args[0]; 
    currentUser = args[1];
    std::string pass = args[2];
    
    std::string host = hostport.substr(0, hostport.find(":"));

    return "CONNECT\n"
           "accept-version:1.2\n"
           "host:+" + host + "\n" 
           "login:" + currentUser + "\n"
           "passcode:" + pass + "\n"
           "\n" + 
           '\0'; 
}

std::string StompProtocol::buildSubscribe(const std::vector<std::string>& args) {
    if (args.empty()) return "";
    std::string topic = args[0];

    int id = subscriptionIdCounter++;
    topicToSubId[topic] = id;

    return "SUBSCRIBE\n"
           "destination:/" + topic + "\n"
           "id:" + std::to_string(id) + "\n"
           "receipt:" + std::to_string(receiptIdCounter++) + "\n" 
           "\n" + 
           '\0';
}

std::string StompProtocol::buildUnsubscribe(const std::vector<std::string>& args) {
    if (args.empty()) return "";
    std::string topic = args[0];

    if (topicToSubId.find(topic) == topicToSubId.end()) {
        std::cout << "Error: You are not subscribed to " << topic << std::endl;
        return "";
    }
    int id = topicToSubId[topic];
    topicToSubId.erase(topic); 

    return "UNSUBSCRIBE\n"
           "id:" + std::to_string(id) + "\n"
           "receipt:" + std::to_string(receiptIdCounter++) + "\n"
           "\n" + 
           '\0';
}

std::string StompProtocol::buildSend(const std::vector<std::string>& args) {
    if (args.size() < 1) return "";
    std::string file = args[0];
    names_and_events event = parseEventsFile(file, currentUser); 
    std::string topic = event.team_a_name + "_" + event.team_b_name;
    
    std::string returnedString="";
    for (const Event& e : event.events) {
        returnedString += "SEND\n"
                          "destination:/" + topic + "\n"
                          "file location:"+file+"\n"+ "\n"+
                           "user: " + currentUser + "\n"
                           "team a: " + event.team_a_name + "\n"
                            "team b: " + event.team_b_name + "\n"
                            "event name: " + e.get_name() + "\n"
                            "time: " + std::to_string(e.get_time()) + "\n"
                            "general game updates:"+"\n";
        for (const auto& update : e.get_game_updates()) {
            returnedString += "    " + update.first + ": " + update.second + "\n";
        }
        returnedString += "team a updates:\n";
        for (const auto& update : e.get_team_a_updates()) {
            returnedString += "    " + update.first + ": " + update.second + "\n";
        }      
        returnedString += "team b updates:\n";
        for (const auto& update : e.get_team_b_updates()) {
            returnedString += "    " + update.first + ": " + update.second + "\n";     
        }  
        returnedString += "description:\n";
        returnedString += e.get_discription() + "\n";
        returnedString += '\0';
    }    
    return returnedString;
}

std::string StompProtocol::buildSummary(const std::vector<std::string> &args)
{
    std::lock_guard<std::mutex> lock(protocolMutex); //lock gamesEvents during summary generation

    std::string summaryString = "";
    const names_and_events &game = gamesEvents[args[0]];
    std::string reportingUser = args[1];
    summaryString += game.team_a_name + " vs " + game.team_b_name + "\n";

    std::map<std::string, std::string> genStats;
    std::map<std::string, std::string> aStats;
    std::map<std::string, std::string> bStats;

    std::string gameReports = "Game event Reports:\n";
    std::vector<Event> events = game.events;
    std::sort(events.begin(), events.end(), [](const Event &a, const Event &b) {
        if(a.get_game_updates().find("before halftime")==a.get_game_updates().end() ||
           b.get_game_updates().find("before halftime")==b.get_game_updates().end())
            return a.get_time() < b.get_time();

        if(a.get_game_updates().at("before halftime") == "true"&& b.get_game_updates().at("before halftime") == "false")
            return true;
        if(a.get_game_updates().at("before halftime") == "false"&& b.get_game_updates().at("before halftime") == "true")
            return false;
        return a.get_time() < b.get_time();
    });

    for (const Event &e : events)
    {
        if (e.get_user() != reportingUser)
            continue;
        for (const auto &pair : e.get_game_updates())
        {
            genStats[pair.first] = pair.second;
        }
        for (const auto &pair : e.get_team_a_updates())
        {
            aStats[pair.first] = pair.second;
        }
        for (const auto &pair : e.get_team_b_updates())
        {
            bStats[pair.first] = pair.second;
        }
        gameReports += std::to_string(e.get_time()) + " - " + e.get_name() + ":\n\n" + e.get_discription() + "\n\n\n";
    }
    summaryString += "Game stats:\n";
    summaryString += "General Stats:\n";
    for (const auto &stat : genStats)
    {
        summaryString += stat.first + ": " + stat.second + "\n";
    }
    summaryString += game.team_a_name + " stats:\n";
    for (const auto &stat : aStats)
    {
        summaryString += stat.first + ": " + stat.second + "\n";
    }
    summaryString += game.team_b_name + " stats:\n";
    for (const auto &stat : bStats)
    {
        summaryString += stat.first + ": " + stat.second + "\n";
    }
    summaryString += "\n" + gameReports;
    return summaryString;
}

std::string StompProtocol::buildDisconnect() {
    int receipt = receiptIdCounter++;
    disconnectId = receipt;    
    return "DISCONNECT\n"
           "receipt:" + std::to_string(receipt) + "\n"
           "\n" +
           '\0';
}

bool StompProtocol::processServerFrame(const std::string& frame) {
    Frame decodedFrame = StompEncoderDecoder::decode(frame);
    std::string command = decodedFrame.command;

    if (command == "CONNECTED") {
        //std::cout << "Connected to server successfully." << std::endl;
        return true;
    } 
    else if (command == "RECEIPT") {
        std::string receiptId = decodedFrame.headers["receipt-id"];
        //std::cout << "Received receipt for ID: " << receiptId << std::endl;
        

        if (disconnectId != -1 && std::stoi(receiptId) == disconnectId) {
            //std::cout << "Logout receipt received. Disconnecting..." << std::endl;
            disconnectId = -1; 
            return false; 
        }
    } 
    else if (command == "ERROR") {
        std::cout << "Error from server: " << decodedFrame.headers["message"] << std::endl;
        return false; 
    }
    else if (command == "MESSAGE")
    {
        std::string body = decodedFrame.body;
        Event event(body);
        std::string sender = event.get_user();
        std::string topic = decodedFrame.headers["destination"].substr(1);

        std::map<std::string, std::string> generalUpdates = event.get_game_updates();

        std::lock_guard<std::mutex> lock(protocolMutex); // lock gamesEvents during update
        if (generalUpdates.count("before halftime"))
        {
            topicsHalftimeState[topic][sender] = generalUpdates["before halftime"];
        }
        else
        {
            std::string state = "true";
            if (topicsHalftimeState.count(topic) && topicsHalftimeState[topic].count(sender))
            {
                state = topicsHalftimeState[topic][sender];
            }

            event.add_game_update("before halftime", state);
        }

        if (gamesEvents.find(topic) == gamesEvents.end())
        {
            gamesEvents[topic] = names_and_events{event.get_team_a_name(), event.get_team_b_name(), std::vector<Event>()};
        }

        gamesEvents[topic].team_a_name = event.get_team_a_name();
        gamesEvents[topic].team_b_name = event.get_team_b_name();
        gamesEvents[topic].events.push_back(event);
    }

    return true;
}

void StompProtocol::clear() {
    std::lock_guard<std::mutex> lock(protocolMutex);
    currentUser = "";
    topicToSubId.clear();
    gamesEvents.clear();
    topicsHalftimeState.clear();
    receiptIdCounter = 0;
    subscriptionIdCounter = 0;
    disconnectId = -1;
}
