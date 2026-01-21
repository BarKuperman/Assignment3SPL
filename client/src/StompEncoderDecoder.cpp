#include "../include/StompEncoderDecoder.h"
#include <sstream>
#include <iostream>

Frame StompEncoderDecoder::decode(const std::string& rawMessage) {
    Frame frame;
    std::stringstream ss(rawMessage);
    std::string line;

    if (std::getline(ss, line)) {
        frame.command = line;
    }

    while (std::getline(ss, line) && !line.empty()) {
        size_t colonPos = line.find(':');
        if (colonPos != std::string::npos) {
            std::string key = line.substr(0, colonPos);
            std::string value = line.substr(colonPos + 1);
            frame.headers[key] = value;
        }
    }

    std::string bodyContent;
    char c;
    while (ss.get(c)) {
        if (c == '\0') break;
        bodyContent += c;
    }
    frame.body = bodyContent;

    return frame;
}


std::string StompEncoderDecoder::encode(const Frame& frame) {
    std::stringstream ss;

    
    ss << frame.command << "\n";

    for (const auto& pair : frame.headers) {
        ss << pair.first << ":" << pair.second << "\n";
    }

    ss << "\n";

    if (!frame.body.empty()) {
        ss << frame.body;
    }
    
    std::string finalString = ss.str();
    finalString += '\0'; 
    
    return finalString;
}