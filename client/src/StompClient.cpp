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
	if(loggedIn) {
		std::string frame = protocol.processInput("logout");
		connectionHandler->sendBytes(frame.c_str(), frame.length());
		loggedIn = false;
	}
	shouldTerminate = true;
	connectionHandler->close();
	// if(socketThread != nullptr) {
	// 	socketThread->join();
	// }
	if(connectionHandler != nullptr)
		delete connectionHandler;
	if(socketThread != nullptr)
		delete socketThread;
	std::cout << "Connection closed." << std::endl;
}

// void readTask(ConnectionHandler* connectionHandler, StompProtocol* protocol) {
//     while (!shouldTerminate) {
//         std::string answer;
        
//         // Blocking read from socket
//         if (!connectionHandler->getFrameAscii(answer, '\0')) {
//             std::cout << "Disconnected from server." << std::endl;
//             loggedIn = false;
//             shouldTerminate = true;
//             closeConnection(connectionHandler);
//             break;
//         }


//         // Process the frame
//         bool res = protocol->processServerFrame(answer);
		
// 		if(!res) {
// 			loggedIn = false;
// 			// shouldTerminate = true;
// 			// closeConnection(connectionHandler);
// 			break;
// 		}
//     }
// }

void readTask(ConnectionHandler* connectionHandler, StompProtocol* protocol) {
    while (true) {
        std::string answer;
        
        // If getFrameAscii returns false, it means Server disconnected (EOF)
        if (!connectionHandler->getFrameAscii(answer, '\0')) {
            std::cout << "Disconnected from server." << std::endl;
            break; // Just break. Main thread will handle the rest.
        }

        // If processServerFrame returns false (Receipt received), we stop.
        if (!protocol->processServerFrame(answer)) {
            break; 
        }
    }
}

void readConnectedTask(ConnectionHandler* connectionHandler, StompProtocol* protocol) {
	std::string answer;
	
	// Blocking read from socket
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
		//TODO: process error frame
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
	// TODO: implement the STOMP client

	while (!shouldTerminate)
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
				std::cout << "The client is already logged in, log out before trying again" << std::endl;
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
			// Process other commands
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

			// 1. Send DISCONNECT
			std::string frame = protocol.processInput(line);
			if (!frame.empty())
			{
				connectionHandler->sendBytes(frame.c_str(), frame.length());
			}

			// 2. Wait for Thread to Finish
			// The readTask will stop automatically when it receives the RECEIPT
			if (socketThread != nullptr && socketThread->joinable())
			{
				socketThread->join();
			}

			// 3. Delete Objects
			if (socketThread != nullptr)
			{
				delete socketThread;
				socketThread = nullptr;
			}
			if (connectionHandler != nullptr)
			{
				delete connectionHandler; // This closes the socket
				connectionHandler = nullptr;
			}

			// 4. RESET PROTOCOL FOR NEXT USER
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
			//std::cout << "FATAL ERROR: Unknown command " << command << std::endl;
			//closeConnection(connectionHandler);
			std::cout << "Error: Unknown command, try again " << command << std::endl;
		}
	}
	if (socketThread->joinable()) {
		shouldTerminate = true;
        socketThread->join();
    }
	return 0;
}
