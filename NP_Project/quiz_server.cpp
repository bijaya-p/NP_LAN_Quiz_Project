/*
 * Quiz Server - LAN-based Quiz Game
 * Uses BSD/POSIX sockets with thread-per-client model
 * Manages quiz flow, timing, and scoring for multiple clients
 */

#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <map>
#include <mutex>
#include <netinet/in.h>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <vector>

#define PORT 8080
#define BUFFER_SIZE 1024
#define QUESTION_TIMEOUT 10

// Structure to hold quiz question data
struct Question {
  int id;
  std::string text;
  std::string optionA;
  std::string optionB;
  std::string optionC;
  std::string optionD;
  char correctAnswer;
};

// Structure to hold client information
struct Client {
  int socket;
  std::string username;
  int score;
  bool answered;
  char lastAnswer;
};

// Global variables protected by mutex
std::vector<Client> clients;
std::mutex clientsMutex;

// Hard-coded quiz questions
std::vector<Question> questions = {
    {1, "What is the capital of France?", "London", "Berlin", "Paris", "Madrid",
     'C'},
    {2, "What is 2 + 2?", "3", "4", "5", "6", 'B'},
    {3, "Which planet is known as the Red Planet?", "Venus", "Mars", "Jupiter",
     "Saturn", 'B'},
    {4, "Who wrote 'Romeo and Juliet'?", "Charles Dickens",
     "William Shakespeare", "Jane Austen", "Mark Twain", 'B'},
    {5, "What is the largest ocean on Earth?", "Atlantic", "Indian", "Arctic",
     "Pacific", 'D'}};

// Send message to a specific client
void sendMessage(int clientSocket, const std::string &message) {
  send(clientSocket, message.c_str(), message.length(), 0);
}

// Broadcast message to all connected clients
void broadcastMessage(const std::string &message) {
  std::lock_guard<std::mutex> lock(clientsMutex);
  for (const auto &client : clients) {
    sendMessage(client.socket, message);
  }
}

// Handle client registration
bool registerClient(int clientSocket, const std::string &username) {
  std::lock_guard<std::mutex> lock(clientsMutex);

  // Check if username already exists
  for (const auto &client : clients) {
    if (client.username == username) {
      return false;
    }
  }

  // Add new client
  Client newClient;
  newClient.socket = clientSocket;
  newClient.username = username;
  newClient.score = 0;
  newClient.answered = false;
  newClient.lastAnswer = ' '; // Initialize
  clients.push_back(newClient);

  std::cout << "Client registered: " << username << std::endl;
  return true;
}

// Handle client connection in separate thread
void handleClient(int clientSocket) {
  char buffer[BUFFER_SIZE];
  bool registered = false;

  while (true) {
    memset(buffer, 0, BUFFER_SIZE);
    int bytesReceived = recv(clientSocket, buffer, BUFFER_SIZE - 1, 0);

    if (bytesReceived <= 0) {
      // Client disconnected
      break;
    }

    std::string message(buffer);

    // Parse message
    size_t delimiterPos = message.find('|');
    if (delimiterPos == std::string::npos) {
      continue;
    }

    std::string command = message.substr(0, delimiterPos);
    std::string data = message.substr(delimiterPos + 1);

    // Handle JOIN command
    if (command == "JOIN" && !registered) {
      if (registerClient(clientSocket, data)) {
        sendMessage(clientSocket, "REGISTERED|OK\n");
        registered = true;
      } else {
        sendMessage(clientSocket, "REGISTERED|FAIL\n");
      }
    }
    // Handle ANSWER command
    else if (command == "ANSWER" && registered) {
      std::lock_guard<std::mutex> lock(clientsMutex);
      for (auto &client : clients) {
        if (client.socket == clientSocket) {
          // Only accept the first answer
          if (!client.answered && data.length() > 0) {
            client.lastAnswer = toupper(data[0]);
            client.answered = true;
            std::cout << "Received answer " << client.lastAnswer << " from "
                      << client.username << std::endl;
          }
          break;
        }
      }
    }
  }
  // Remove client on disconnect
  std::lock_guard<std::mutex> lock(clientsMutex);
  for (auto it = clients.begin(); it != clients.end(); ++it) {
    if (it->socket == clientSocket) {
      std::cout << "Client disconnected: " << it->username << std::endl;
      clients.erase(it);
      break;
    }
  }

  close(clientSocket);
}

// Broadcast question to all clients
void broadcastQuestion(const Question &q) {
  std::ostringstream oss;
  oss << "QUESTION|" << q.id << "|" << q.text << "\n";
  oss << "A|" << q.optionA << "\n";
  oss << "B|" << q.optionB << "\n";
  oss << "C|" << q.optionC << "\n";
  oss << "D|" << q.optionD << "\n";

  broadcastMessage(oss.str());
  std::cout << "Question " << q.id << " broadcasted" << std::endl;
}

// Wait for answers with timeout
void collectAnswers(const Question &q) {
  // Reset answered flags
  {
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (auto &client : clients) {
      client.answered = false;
      client.lastAnswer = ' ';
    }
  }

  // Wait for answers with timeout
  std::cout << "Collecting answers for 10 seconds..." << std::endl;
  for (int i = 0; i < QUESTION_TIMEOUT; i++) {
    sleep(1);

    // Optional: Check if everyone has answered to end early
    std::lock_guard<std::mutex> lock(clientsMutex);
    bool allAnswered = true;
    if (clients.empty())
      allAnswered = false;
    for (const auto &client : clients) {
      if (!client.answered) {
        allAnswered = false;
        break;
      }
    }
    if (allAnswered)
      break;
  }

  // Grade the answers
  {
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (auto &client : clients) {
      if (client.answered && client.lastAnswer == q.correctAnswer) {
        client.score += 10;
        std::cout << client.username << " got it right!" << std::endl;
      }
    }
  }

  std::cout << "Answer collection finished." << std::endl;
}

// Broadcast scores after each question
void broadcastScores() {
  std::vector<std::string> scoreMessages;
  {
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (const auto &client : clients) {
      std::ostringstream oss;
      oss << "SCORE|" << client.username << "|" << client.score << "\n";
      scoreMessages.push_back(oss.str());
    }
  }

  for (const auto &msg : scoreMessages) {
    broadcastMessage(msg);
  }

  std::cout << "Scores broadcasted" << std::endl;
}

// Broadcast final leaderboard
void broadcastLeaderboard() {
  std::string leaderboardMsg;
  {
    std::lock_guard<std::mutex> lock(clientsMutex);
    std::ostringstream oss;
    oss << "LEADERBOARD";
    for (const auto &client : clients) {
      oss << "|" << client.username << ":" << client.score;
    }
    oss << "\n";
    leaderboardMsg = oss.str();
  }

  broadcastMessage(leaderboardMsg);
  std::cout << "Leaderboard broadcasted" << std::endl;
}

// Run the quiz
void runQuiz() {
  // Wait for at least one client to connect
  std::cout << "Waiting for players to join..." << std::endl;
  while (true) {
    {
      std::lock_guard<std::mutex> lock(clientsMutex);
      if (!clients.empty()) {
        break;
      }
    }
    sleep(1);
  }

  std::cout << "Player connected! Waiting 10 seconds for others to join..."
            << std::endl;
  sleep(10);

  // Process each question
  for (const auto &question : questions) {
    broadcastQuestion(question);
    collectAnswers(question);
    broadcastScores();
    sleep(2); // Brief pause between questions
  }

  // Send final leaderboard
  broadcastLeaderboard();

  // Send quiz end signal
  broadcastMessage("QUIZ_END\n");
  std::cout << "Quiz completed!" << std::endl;
}

int main() {
  int serverSocket, clientSocket;
  struct sockaddr_in serverAddr, clientAddr;
  socklen_t clientAddrLen = sizeof(clientAddr);

  // Create TCP socket
  serverSocket = socket(AF_INET, SOCK_STREAM, 0);
  if (serverSocket < 0) {
    std::cerr << "Error creating socket" << std::endl;
    return 1;
  }

  // Set socket options to reuse address
  int opt = 1;
  setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  // Configure server address
  memset(&serverAddr, 0, sizeof(serverAddr));
  serverAddr.sin_family = AF_INET;
  serverAddr.sin_addr.s_addr = INADDR_ANY;
  serverAddr.sin_port = htons(PORT);

  // Bind socket to port
  if (bind(serverSocket, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) <
      0) {
    std::cerr << "Error binding socket" << std::endl;
    close(serverSocket);
    return 1;
  }

  // Listen for connections
  if (listen(serverSocket, 5) < 0) {
    std::cerr << "Error listening on socket" << std::endl;
    close(serverSocket);
    return 1;
  }

  std::cout << "Quiz Server started on port " << PORT << std::endl;
  std::cout << "Waiting for clients to connect..." << std::endl;

  // Start quiz in separate thread after delay
  std::thread quizThread(runQuiz);

  // Accept client connections
  while (true) {
    clientSocket =
        accept(serverSocket, (struct sockaddr *)&clientAddr, &clientAddrLen);

    if (clientSocket < 0) {
      std::cerr << "Error accepting client" << std::endl;
      continue;
    }

    std::cout << "New client connected" << std::endl;

    // Handle client in separate thread
    std::thread clientThread(handleClient, clientSocket);
    clientThread.detach();
  }

  // Wait for quiz to complete
  quizThread.join();

  // Close all client sockets
  {
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (const auto &client : clients) {
      close(client.socket);
    }
  }

  close(serverSocket);
  return 0;
}
