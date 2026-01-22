#include <stdlib.h>
#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <thread>
#include <atomic>
#include "../include/StompEncoderDecoder.h"
#include "../include/ConnectionHandler.h"
#include "../include/StompProtocol.h"

std::atomic<bool> loggedIn(false);
std::atomic<bool> shouldTerminate(false);
std::string username;
StompProtocol protocol;
ConnectionHandler *connectionHandler;
std::thread *socketThread = nullptr;

void closeConnection(ConnectionHandler* connectionHandler) {
	shouldTerminate = true;
	if(loggedIn && connectionHandler != nullptr) {
		std::string frame = protocol.processInput("logout");
		connectionHandler->sendBytes(frame.c_str(), frame.length());
		loggedIn = false;
	}
	shouldTerminate = true;
	if (connectionHandler != nullptr) {
        connectionHandler->close();
    }	
	if (socketThread != nullptr) {
        if (socketThread->joinable()) {
            socketThread->join();
        }
        delete socketThread;
        socketThread = nullptr;
    }
	if (connectionHandler != nullptr) {
        delete connectionHandler;
        connectionHandler = nullptr; // Important for safety
    }
	loggedIn = false;
	std::cout << "Connection closed." << std::endl;
}

void readTask(ConnectionHandler* connectionHandler, StompProtocol* protocol) {
    while (true) {
        std::string answer;
        
        if (!connectionHandler->getFrameAscii(answer, '\0')) {
            std::cout << "Disconnected from server." << std::endl;
			loggedIn = false;
            break; 
        }

        if (!protocol->processServerFrame(answer)) {
			std::cout << "Disconnected." << std::endl; // Explicitly tell the user
			loggedIn = false;
            break; 
        }
    }
}

void readConnectedTask(ConnectionHandler* connectionHandler, StompProtocol* protocol) {
	std::string answer;
	
	if (!connectionHandler->getFrameAscii(answer, '\0')) {
		std::cout << "Disconnected from server." << std::endl;
		loggedIn = false;
		return;
	}
	Frame frame = StompEncoderDecoder::decode(answer);
	if(frame.command == "CONNECTED") {
		loggedIn = true;
		std::cout << "Login successful" << std::endl;
		readTask(connectionHandler, protocol);
	} else {
		if(frame.command == "ERROR") {
			std::cout << frame.headers["message"] << std::endl;
		}else {
			std::cout << "Login failed: Unknown response from server." << std::endl;
		}
		loggedIn = false;
		return;
	}
}

int main(int argc, char *argv[])
{

	while (!shouldTerminate)
	{
		const short bufsize = 1024;
		char buf[bufsize];
		std::cin.getline(buf, bufsize);
		std::string line(buf);

		std::vector<std::string> words = split(line, ' ');

		std::string command = words[0];

		if (command == "login")
		{
			if (loggedIn)
			{
				std::cout << "The client is already logged in, log out before trying again" << std::endl;
				continue;
			}
			if (words.size() < 4)
			{
				std::cout << "Error: Insufficient arguments for login." << std::endl;
				continue;
			}
			if (socketThread != nullptr)
			{
				if (socketThread->joinable())
				{
					socketThread->join();
				}
				delete socketThread;
				socketThread = nullptr;
			}
			if (connectionHandler != nullptr)
			{
				delete connectionHandler;
				connectionHandler = nullptr;
			}
			std::string hostPort = words[1];
			username = words[2];
			std::string password = words[3];

			std::string host = hostPort.substr(0, hostPort.find(":"));
			short port = std::stoi(hostPort.substr(hostPort.find(":") + 1));

			connectionHandler = new ConnectionHandler(host, port);
			if (!connectionHandler->connect())
			{
				std::cout << "Could not connect to server" << std::endl;
				closeConnection(connectionHandler);
			}
			std::string frame = protocol.processInput(line);
			connectionHandler->sendBytes(frame.c_str(), frame.length());

			socketThread = new std::thread(readConnectedTask, connectionHandler, &protocol);
		}
		else if (!loggedIn)
		{
			std::cout << "Error: You must be logged in to send commands." << std::endl;
			continue;
		}
		else if (command == "summary")
		{
			protocol.processInput(line);
		}
		else if (command == "join")
		{
			std::string frame = protocol.processInput(line);
			if (!frame.empty())
			{
				if (connectionHandler->sendBytes(frame.c_str(), frame.length()))
				{
					std::cout << "Joined channel " << words[1] << std::endl; // <--- HERE
				}
				else
				{
					std::cout << "Error: Could not send join request." << std::endl;
					closeConnection(connectionHandler);
				}
			}
		}
		else if(command == "exit"){
			std::string frame = protocol.processInput(line);
			if (!frame.empty())
			{
				if (connectionHandler->sendBytes(frame.c_str(), frame.length()))
				{
					std::cout << "Exited channel " << words[1] << std::endl; // <--- HERE
				}
				else
				{
					std::cout << "Error: Could not send exit request." << std::endl;
					closeConnection(connectionHandler);
				}
			}
		}
		else if (command == "logout")
		{

			std::string frame = protocol.processInput(line);
			if (!frame.empty())
			{
				connectionHandler->sendBytes(frame.c_str(), frame.length());
			}

			if (socketThread != nullptr && socketThread->joinable())
			{
				socketThread->join();
			}

			if (socketThread != nullptr)
			{
				delete socketThread;
				socketThread = nullptr;
			}
			if (connectionHandler != nullptr)
			{
				delete connectionHandler; 
				connectionHandler = nullptr;
			}

			
			protocol.clear();

			loggedIn = false;
			std::cout << "Logged out." << std::endl;
		}
		else if (command == "report")
		{
			std::string frame = protocol.processInput(line);
			if (!frame.empty()){
				if (!connectionHandler->sendBytes(frame.c_str(), frame.length())){
					std::cout << "Error: Could not send report request." << std::endl;
					closeConnection(connectionHandler);
				}
			}
		}
		
		else
		{
			
			std::cout << "Error: Unknown command, try again " << command << std::endl;
		}
	}
	if (socketThread->joinable()) {
		shouldTerminate = true;
        socketThread->join();
    }
	return 0;
}
