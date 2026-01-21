#include "../include/event.h"
#include "../include/json.hpp"
#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <vector>
#include <sstream>
using json = nlohmann::json;

Event::Event(std::string team_a_name, std::string team_b_name, std::string name, int time,
             std::map<std::string, std::string> game_updates, std::map<std::string, std::string> team_a_updates,
             std::map<std::string, std::string> team_b_updates, std::string discription,std::string user)
    : team_a_name(team_a_name), team_b_name(team_b_name), name(name),
      time(time), game_updates(game_updates), team_a_updates(team_a_updates),
      team_b_updates(team_b_updates), description(discription), user(user)
{
}

Event::~Event()
{
}
const std::string &Event::get_user() const
{
    return this->user;
}

const std::string &Event::get_team_a_name() const
{
    return this->team_a_name;
}

const std::string &Event::get_team_b_name() const
{
    return this->team_b_name;
}

const std::string &Event::get_name() const
{
    return this->name;
}

int Event::get_time() const
{
    return this->time;
}

const std::map<std::string, std::string> &Event::get_game_updates() const
{
    return this->game_updates;
}

const std::map<std::string, std::string> &Event::get_team_a_updates() const
{
    return this->team_a_updates;
}

const std::map<std::string, std::string> &Event::get_team_b_updates() const
{
    return this->team_b_updates;
}

const std::string &Event::get_discription() const
{
    return this->description;
}

std::vector<std::string> split(const std::string &s, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(s);
    while (std::getline(tokenStream, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}

Event::Event(const std::string &frame_body) : 
    team_a_name(""), team_b_name(""), name(""), time(0), 
    game_updates(), team_a_updates(), team_b_updates(), description("") ,user("")
{
    // Use your existing split function to get lines
    std::vector<std::string> lines = split(frame_body, '\n');
    std::string current_section = "";

    for (std::string line : lines) {
        if (line.empty()) continue;

        if (line.find("user: ") == 0) user = line.substr(6);

        // 1. Handle Metadata Headers
        if (line.find("team a: ") == 0) team_a_name = line.substr(8);
        else if (line.find("team b: ") == 0) team_b_name = line.substr(8);
        else if (line.find("event name: ") == 0) name = line.substr(12);
        else if (line.find("time: ") == 0) time = std::stoi(line.substr(6));
        
        // 2. Identify Section Headers
        else if (line.find("general game updates:") == 0) current_section = "general";
        else if (line.find("team a updates:") == 0) current_section = "team_a";
        else if (line.find("team b updates:") == 0) current_section = "team_b";
        else if (line.find("description:") == 0) current_section = "description";
        
        // 3. Parse Section Content (indented lines with colons)
        else if (line.find("    ") == 0) {
            size_t colon = line.find(':');
            if (colon != std::string::npos) {
                std::string key = line.substr(4, colon - 4);
                std::string value = line.substr(colon + 2);
                
                if (current_section == "general") game_updates[key] = value;
                else if (current_section == "team_a") team_a_updates[key] = value;
                else if (current_section == "team_b") team_b_updates[key] = value;
            }
        } 
        // 4. Handle multiline description
        else if (current_section == "description") {
            description += line + "\n";
        }
    }
}

names_and_events parseEventsFile(std::string json_path, std::string user)
{
    std::ifstream f(json_path);
    json data = json::parse(f);

    std::string team_a_name = data["team a"];
    std::string team_b_name = data["team b"];

    // run over all the events and convert them to Event objects
    std::vector<Event> events;
    for (auto &event : data["events"])
    {
        std::string name = event["event name"];
        int time = event["time"];
        std::string description = event["description"];
        std::map<std::string, std::string> game_updates;
        std::map<std::string, std::string> team_a_updates;
        std::map<std::string, std::string> team_b_updates;
        for (auto &update : event["general game updates"].items())
        {
            if (update.value().is_string())
                game_updates[update.key()] = update.value();
            else
                game_updates[update.key()] = update.value().dump();
        }

        for (auto &update : event["team a updates"].items())
        {
            if (update.value().is_string())
                team_a_updates[update.key()] = update.value();
            else
                team_a_updates[update.key()] = update.value().dump();
        }

        for (auto &update : event["team b updates"].items())
        {
            if (update.value().is_string())
                team_b_updates[update.key()] = update.value();
            else
                team_b_updates[update.key()] = update.value().dump();
        }
        
        events.push_back(Event(team_a_name, team_b_name, name, time, game_updates, team_a_updates, team_b_updates, description, user));
    }
    names_and_events events_and_names{team_a_name, team_b_name, events};

    return events_and_names;
}