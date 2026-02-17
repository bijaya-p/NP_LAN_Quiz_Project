# Quiz Game Testing Guide

## Quick Test (Single Player)

### Step 1: Open Two Terminal Windows

**Terminal 1 - Start the Server:**
```bash
cd /Users/bijayakumarpokharel/Downloads/NP_Project
./quiz_server
```

You should see:
```
Quiz Server started on port 8080
Waiting for clients to connect...
Waiting 5 seconds for clients to connect...
```

**Terminal 2 - Start a Client:**
```bash
cd /Users/bijayakumarpokharel/Downloads/NP_Project
./quiz_client
```

When prompted:
1. **Server IP**: Just press `Enter` (uses default 127.0.0.1)
2. **Username**: Type any name, e.g., `Alice` and press `Enter`

You should see:
```
Connected to server!
Successfully registered! Waiting for quiz to start...
```

### Step 2: Play the Quiz

After 5 seconds, the quiz will start automatically. You'll see:

```
========================================
Question 1: What is the capital of France?
A) London
B) Berlin
C) Paris
D) Madrid
========================================
Enter your answer (A/B/C/D):
```

**Type your answer** (e.g., `C`) and press `Enter`.

The quiz will continue through all 5 questions, then show the final leaderboard.

---

## Full Test (Multiple Players)

### Step 1: Open Four Terminal Windows

**Terminal 1 - Server:**
```bash
cd /Users/bijayakumarpokharel/Downloads/NP_Project
./quiz_server
```

**Terminal 2 - Player 1:**
```bash
cd /Users/bijayakumarpokharel/Downloads/NP_Project
./quiz_client
```
- Press `Enter` for IP
- Username: `Alice`

**Terminal 3 - Player 2:**
```bash
cd /Users/bijayakumarpokharel/Downloads/NP_Project
./quiz_client
```
- Press `Enter` for IP
- Username: `Bob`

**Terminal 4 - Player 3 (Optional):**
```bash
cd /Users/bijayakumarpokharel/Downloads/NP_Project
./quiz_client
```
- Press `Enter` for IP
- Username: `Charlie`

### Step 2: Wait for Quiz to Start

The server waits 5 seconds for all players to connect, then automatically starts the quiz.

### Step 3: Answer Questions

All players will see the same questions at the same time. Each player has 10 seconds to answer.

### Step 4: View Results

After each question, you'll see scores:
```
Score - Alice: 10
Score - Bob: 10
Score - Charlie: 0
```

After all 5 questions, the final leaderboard appears:
```
========================================
FINAL LEADERBOARD
========================================
Alice: 50 points
Bob: 40 points
Charlie: 20 points
========================================
```

---

## Quiz Questions & Answers

Here are all the questions with correct answers:

1. **What is the capital of France?**
   - A) London
   - B) Berlin
   - **C) Paris** ✓
   - D) Madrid

2. **What is 2 + 2?**
   - A) 3
   - **B) 4** ✓
   - C) 5
   - D) 6

3. **Which planet is known as the Red Planet?**
   - A) Venus
   - **B) Mars** ✓
   - C) Jupiter
   - D) Saturn

4. **Who wrote 'Romeo and Juliet'?**
   - A) Charles Dickens
   - **B) William Shakespeare** ✓
   - C) Jane Austen
   - D) Mark Twain

5. **What is the largest ocean on Earth?**
   - A) Atlantic
   - B) Indian
   - C) Arctic
   - **D) Pacific** ✓

**Perfect Score**: 50 points (all 5 correct)

---

## Troubleshooting

### Problem: "Connection failed"
**Solution**: Make sure the server is running first before starting clients.

### Problem: "Registration failed"
**Solution**: Username is already taken. Choose a different username.

### Problem: "Address already in use"
**Solution**: Wait a few seconds and try again, or kill any existing server process:
```bash
lsof -ti:8080 | xargs kill -9
```

### Problem: Server doesn't start quiz
**Solution**: The server waits 5 seconds for clients. Make sure clients connect within this time.

### Problem: Can't enter answer
**Solution**: Only enter A, B, C, or D (case insensitive). Other inputs are ignored.

---

## Testing Scenarios

### Scenario 1: Test Scoring
- Start server + 1 client
- Answer all questions correctly → Should get 50 points
- Answer all questions wrong → Should get 0 points
- Answer 3 correct, 2 wrong → Should get 30 points

### Scenario 2: Test Timeout
- Start server + 1 client
- Don't answer a question (wait 10 seconds) → Should get 0 points for that question
- Quiz should continue to next question automatically

### Scenario 3: Test Multiple Players
- Start server + 3 clients
- Have different players answer correctly
- Verify leaderboard shows correct ranking

### Scenario 4: Test Late Connection
- Start server
- Wait 3 seconds
- Connect client
- Client should still join and participate

### Scenario 5: Test Invalid Input
- Try entering "E" or "5" or "abc"
- Should be rejected and prompt again

---

## Expected Server Output

```
Quiz Server started on port 8080
Waiting for clients to connect...
New client connected
Client registered: Alice
New client connected
Client registered: Bob
Waiting 5 seconds for clients to connect...
Question 1 broadcasted
Alice answered correctly!
Bob answered incorrectly.
Answer collection timeout reached
Scores broadcasted
Question 2 broadcasted
...
Leaderboard broadcasted
Quiz completed!
```

---

## Expected Client Output

```
Enter server IP address (or press Enter for 127.0.0.1): 
Connecting to server...
Connected to server!
Enter your username: Alice
Successfully registered! Waiting for quiz to start...

========================================
Question 1: What is the capital of France?
A) London
B) Berlin
C) Paris
D) Madrid
========================================
Enter your answer (A/B/C/D): C
Answer submitted!
Score - Alice: 10
Score - Bob: 0

========================================
Question 2: What is 2 + 2?
...

========================================
FINAL LEADERBOARD
========================================
Alice: 50 points
Bob: 30 points
========================================

Quiz has ended. Thank you for playing!
```

---

## Tips for Best Experience

1. **Use Split Terminal**: Arrange terminals side-by-side to see all players simultaneously
2. **Start Server First**: Always start the server before any clients
3. **Quick Answers**: You have 10 seconds per question - answer promptly
4. **Case Insensitive**: You can type 'a' or 'A' - both work
5. **One Answer Only**: You can only submit one answer per question

---

## Stopping the Game

- **Clients**: Will exit automatically after quiz ends
- **Server**: Press `Ctrl+C` to stop the server
- **Force Kill**: If needed, use `killall quiz_server` or `killall quiz_client`
