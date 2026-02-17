# LAN-Based Quiz Game - C++ Implementation

A console-based quiz game using TCP sockets for LAN communication on macOS.

## Files
- `quiz_server.cpp` - Multi-threaded TCP server managing quiz flow
- `quiz_client.cpp` - TCP client with dual-threaded architecture

## Compilation

### Server
```bash
g++ -std=c++17 -pthread quiz_server.cpp -o quiz_server
```

### Client
```bash
g++ -std=c++17 -pthread quiz_client.cpp -o quiz_client
```

## Running

### Start Server
```bash
./quiz_server
```
Server will:
- Listen on port 8080
- Wait 5 seconds for clients to connect
- Broadcast 5 questions with 10-second timeout each
- Calculate and display scores
- Show final leaderboard

### Start Client(s)
```bash
./quiz_client
```
Client will:
- Prompt for server IP (default: 127.0.0.1)
- Prompt for username
- Connect and register with server
- Display questions and accept answers (A-D)
- Show scores and final leaderboard

## Protocol

### Client → Server
- `JOIN|username` - Register with username
- `ANSWER|A` - Submit answer (A/B/C/D)

### Server → Client
- `REGISTERED|OK` - Registration successful
- `QUESTION|id|text` - Question broadcast
- `A|option` through `D|option` - Answer options
- `SCORE|username|score` - Score update
- `LEADERBOARD|user1:score1|user2:score2` - Final standings
- `QUIZ_END` - Quiz completion

## Features
- Thread-per-client concurrency
- Mutex-protected shared data
- 10-second answer timeout per question
- +10 points for correct answers
- Input validation (A-D only)
- Clean socket termination
