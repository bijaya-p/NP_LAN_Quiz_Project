/*
 * Quiz Client - LAN-based Quiz Game
 * Connects to quiz server via TCP socket
 * Uses two threads: one for receiving messages, one for user input
 */

#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <mutex>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

#define PORT 8080
#define BUFFER_SIZE 1024

// Global variables
int clientSocket;
bool quizActive = true;
bool waitingForAnswer = false;
std::mutex outputMutex;

// Thread-safe console output
void printMessage(const std::string &message) {
  std::lock_guard<std::mutex> lock(outputMutex);
  std::cout << message << std::endl;
}

// Send message to server
void sendMessage(const std::string &message) {
  send(clientSocket, message.c_str(), message.length(), 0);
}

// Parse and display question
void displayQuestion(const std::string &data) {
  // Parse QUESTION|id|text format
  size_t firstDelim = data.find('|');
  size_t secondDelim = data.find('|', firstDelim + 1);

  if (secondDelim != std::string::npos) {
    std::string questionId =
        data.substr(firstDelim + 1, secondDelim - firstDelim - 1);
    std::string questionText = data.substr(secondDelim + 1);

    printMessage("\n========================================");
    printMessage("Question " + questionId + ": " + questionText);
  }
}

// Display option
void displayOption(const std::string &data) {
  // Parse A|option format
  size_t delimiterPos = data.find('|');
  if (delimiterPos != std::string::npos) {
    std::string option = data.substr(0, delimiterPos);
    std::string text = data.substr(delimiterPos + 1);
    printMessage(option + ") " + text);
  }
}

// Display score
void displayScore(const std::string &data) {
  // Parse SCORE|username|score format
  size_t firstDelim = data.find('|');
  size_t secondDelim = data.find('|', firstDelim + 1);

  if (secondDelim != std::string::npos) {
    std::string username =
        data.substr(firstDelim + 1, secondDelim - firstDelim - 1);
    std::string score = data.substr(secondDelim + 1);
    printMessage("Score - " + username + ": " + score);
  }
}

// Display leaderboard
void displayLeaderboard(const std::string &data) {
  printMessage("\n========================================");
  printMessage("FINAL LEADERBOARD");
  printMessage("========================================");

  // Parse LEADERBOARD|user1:score1|user2:score2 format
  size_t pos = data.find('|');
  std::string remaining = data.substr(pos + 1);

  while (!remaining.empty()) {
    size_t nextDelim = remaining.find('|');
    std::string entry;

    if (nextDelim != std::string::npos) {
      entry = remaining.substr(0, nextDelim);
      remaining = remaining.substr(nextDelim + 1);
    } else {
      entry = remaining;
      remaining = "";
    }

    // Parse user:score
    size_t colonPos = entry.find(':');
    if (colonPos != std::string::npos) {
      std::string username = entry.substr(0, colonPos);
      std::string score = entry.substr(colonPos + 1);
      printMessage(username + ": " + score + " points");
    }
  }

  printMessage("========================================");
}

// Thread to receive messages from server
void receiveMessages() {
  char buffer[BUFFER_SIZE];
  std::string currentQuestion;

  while (quizActive) {
    memset(buffer, 0, BUFFER_SIZE);
    int bytesReceived = recv(clientSocket, buffer, BUFFER_SIZE - 1, 0);

    if (bytesReceived <= 0) {
      printMessage("Disconnected from server");
      quizActive = false;
      break;
    }

    std::string message(buffer);

    // Split message by newlines (server may send multiple lines)
    size_t pos = 0;
    while (pos < message.length()) {
      size_t newlinePos = message.find('\n', pos);
      std::string line;

      if (newlinePos != std::string::npos) {
        line = message.substr(pos, newlinePos - pos);
        pos = newlinePos + 1;
      } else {
        line = message.substr(pos);
        pos = message.length();
      }

      if (line.empty()) {
        continue;
      }

      // Parse command
      size_t delimiterPos = line.find('|');
      if (delimiterPos == std::string::npos) {
        continue;
      }

      std::string command = line.substr(0, delimiterPos);
      std::string data = line;

      // Handle different message types
      if (command == "REGISTERED") {
        std::string status = line.substr(delimiterPos + 1);
        if (status == "OK") {
          printMessage("Successfully registered! Waiting for quiz to start...");
        } else {
          printMessage("Registration failed. Username may be taken.");
        }
      } else if (command == "QUESTION") {
        displayQuestion(data);
        waitingForAnswer = true;
      } else if (command == "A" || command == "B" || command == "C" ||
                 command == "D") {
        displayOption(data);

        // After option D, prompt for answer
        if (command == "D") {
          printMessage("========================================");
          printMessage("Enter your answer (A/B/C/D): ");
        }
      } else if (command == "SCORE") {
        displayScore(data);
      } else if (command == "LEADERBOARD") {
        displayLeaderboard(data);
      } else if (command == "QUIZ_END") {
        printMessage("\nQuiz has ended. Thank you for playing!");
        quizActive = false;
      }
    }
  }
}

// Thread to handle user input
void handleUserInput() {
  std::string input;

  while (quizActive) {
    if (waitingForAnswer) {
      std::getline(std::cin, input);

      // Validate input
      if (input.length() > 0) {
        char answer = toupper(input[0]);

        if (answer >= 'A' && answer <= 'D') {
          // Send answer to server
          std::string message = "ANSWER|";
          message += answer;
          sendMessage(message);

          waitingForAnswer = false;
          printMessage("Answer submitted!");
        } else {
          printMessage("Invalid input. Please enter A, B, C, or D: ");
        }
      }
    } else {
      // Small delay to prevent busy waiting
      usleep(100000); // 100ms
    }
  }
}

int main() {
  struct sockaddr_in serverAddr;
  std::string username;
  std::string serverIP;

  // Get server IP from user
  std::cout << "Enter server IP address (or press Enter for 127.0.0.1): ";
  std::getline(std::cin, serverIP);

  if (serverIP.empty()) {
    serverIP = "127.0.0.1";
  }

  // Create TCP socket
  clientSocket = socket(AF_INET, SOCK_STREAM, 0);
  if (clientSocket < 0) {
    std::cerr << "Error creating socket" << std::endl;
    return 1;
  }

  // Configure server address
  memset(&serverAddr, 0, sizeof(serverAddr));
  serverAddr.sin_family = AF_INET;
  serverAddr.sin_port = htons(PORT);

  // Convert IP address
  if (inet_pton(AF_INET, serverIP.c_str(), &serverAddr.sin_addr) <= 0) {
    std::cerr << "Invalid IP address" << std::endl;
    close(clientSocket);
    return 1;
  }

  // Connect to server
  std::cout << "Connecting to server..." << std::endl;
  if (connect(clientSocket, (struct sockaddr *)&serverAddr,
              sizeof(serverAddr)) < 0) {
    std::cerr << "Connection failed" << std::endl;
    close(clientSocket);
    return 1;
  }

  std::cout << "Connected to server!" << std::endl;

  // Get username from user
  std::cout << "Enter your username: ";
  std::getline(std::cin, username);

  // Send JOIN message
  std::string joinMessage = "JOIN|" + username;
  sendMessage(joinMessage);

  // Start receiver thread
  std::thread receiverThread(receiveMessages);

  // Start input handler thread
  std::thread inputThread(handleUserInput);

  // Wait for threads to complete
  receiverThread.join();
  inputThread.join();

  // Close socket
  close(clientSocket);

  return 0;
}
