#include <stdlib.h>
#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include "../include/ConnectionHandler.h"
#include "../include/StompProtocol.h"

bool loggedIn;
std::string username;

std::vector<std::string> split(const std::string &s, char delimiter)
{
	std::vector<std::string> tokens;
	std::string token;
	std::istringstream tokenStream(s);
	while (std::getline(tokenStream, token, delimiter))
	{
		tokens.push_back(token);
	}
	return tokens;
}

int main(int argc, char *argv[])
{
	// TODO: implement the STOMP client
	loggedIn = false;
	StompProtocol protocol;
	ConnectionHandler* connectionHandler;
	while (1)
	{
		const short bufsize = 1024;
		char buf[bufsize];
		std::cin.getline(buf, bufsize);
		std::string line(buf);

		// 1. Split input into words
		std::vector<std::string> words = split(line, ' ');

		std::string command = words[0];

		if (command == "login")
		{
			if (loggedIn)
			{
				std::cout << " The client is already logged in, log out before trying again" << std::endl;
				continue;
			}
			if (words.size() < 4)
			{
				std::cout << "Error: Insufficient arguments for login." << std::endl;
				continue;
			}
			std::string hostPort = words[1];
			username = words[2];
			std::string password = words[3];
			
			std::string host = hostPort.substr(0, hostPort.find(":"));
			short port = std::stoi(hostPort.substr(hostPort.find(":") + 1));

			connectionHandler = new ConnectionHandler(host, port);
			if (!connectionHandler->connect())
			{
				std::cerr << "Could not connect to server" << std::endl;
				continue;
			}
			std::string frame = protocol.processInput(line);
			connectionHandler->sendBytes(frame.c_str(), frame.length());
		}
		else if(command == "summary"){
			protocol.processInput(line);
		}
		else{
			if (!loggedIn)
			{
				std::cout << "Error: You must be logged in to send commands." << std::endl;
				continue;
			}
			// Process other commands
			std::string frame = protocol.processInput(line);
			connectionHandler->sendBytes(frame.c_str(), frame.length());
		}

	}
}
