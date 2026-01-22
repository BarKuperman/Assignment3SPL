#pragma once

#include <string>
#include <map>
#include <vector>

// 1. The Frame Object
struct Frame {
    std::string command;
    std::map<std::string, std::string> headers;
    std::string body;

    Frame() : command(""), headers(), body("") {}
    
    // Helper to quick-add headers
    void addHeader(const std::string& key, const std::string& value) {
        headers[key] = value;
    }
};

// 2. The Encoder/Decoder Class
class StompEncoderDecoder {
public:
    // Decodes a raw string (received from socket) into a Frame object
    static Frame decode(const std::string& rawMessage);

    // Encodes a Frame object into a raw string (ready to send to socket)
    static std::string encode(const Frame& frame);
};