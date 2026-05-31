# CPD Assignment 2 — Secure Distributed Chat

Java SE 21 client/server chat system for the CPD 2025/2026 Distributed Systems assignment.

The project implements an authenticated chat server over secure TCP/TLS, with multiple chat rooms, AI rooms using Ollama, virtual-thread concurrency, lock-based synchronization, slow-client protection, and token-based reconnect after broken connections.

## Requirements

- Java 21 or newer **JDK**. A JRE is not enough because the project needs `javac`.
- `keytool`, included with the JDK, for development TLS certificates.
- Optional for AI rooms: Ollama installed and running locally.

Check your installation:

```bash
java -version
javac -version
keytool -help
```

On Ubuntu/Debian, install the JDK with:

```bash
sudo apt install openjdk-21-jdk
```

## Running the project

Run all commands from the `assign2/` directory.

Start the server:

```bash
./scripts/run-server.sh 12345
```

Start one or more clients in separate terminals:

```bash
./scripts/run-client.sh localhost 12345
```

On Windows:

```bat
scripts\run-server.bat 12345
scripts\run-client.bat localhost 12345
```

The scripts check for a Java 21+ JDK, generate development TLS files if needed, set `JAVA_HOME` from `javac`, and then run the appropriate Gradle task.

Expected server output includes:

```text
Secure chat server listening on port 12345
TLS protocols=[TLSv1.3], cipherSuites=[TLS_AES_128_GCM_SHA256, TLS_AES_256_GCM_SHA384]
```

## Quick example

Client 1:

```text
LOGIN alice alice
LIST_ROOMS
JOIN Library
MSG Hello everyone!
```

Client 2:

```text
LOGIN bob bob
JOIN Library
MSG Hi Alice!
```

Example room output:

```text
MSG Library System: [alice enters the room]
MSG Library alice: Hello everyone!
MSG Library System: [bob enters the room]
MSG Library bob: Hi Alice!
```

## Commands

Before authentication:

```text
REGISTER <username> <password>
LOGIN <username> <password>
RESUME <token>
HELP
QUIT
```

After authentication:

```text
LIST_ROOMS
JOIN <roomName>
CREATE_AI_ROOM <roomName> | <prompt>
MSG <message>
AI [optional prompt]
LEAVE
HELP
LOGOUT
QUIT
```

Main command meanings:

| Command | Meaning |
|---|---|
| `REGISTER` | Creates a persistent user. |
| `LOGIN` | Authenticates and returns a session token. |
| `RESUME` | Reconnects using a valid token. |
| `LIST_ROOMS` | Lists available rooms. |
| `JOIN` | Enters a room. Unknown normal rooms are created automatically. |
| `CREATE_AI_ROOM` | Creates an AI room with a fixed prompt. |
| `MSG` | Sends a message to the current room. |
| `AI` | Manually asks the Bot to answer in the current AI room. |
| `LEAVE` | Leaves the current room. |
| `LOGOUT` | Invalidates the token and ends the session. |
| `QUIT` | Closes the client connection without intentionally invalidating the token. |

## Default users and persistence

On first server run, if `data/users.txt` does not exist, the server creates:

```text
alice / alice
bob / bob
eve / eve
```

New users are stored in:

```text
data/users.txt
```

Passwords are stored with salted PBKDF2 hashes, not plaintext.

## TLS certificates

The project uses server-authenticated TLS.

Generated runtime files:

```text
certs/server-keystore.p12
certs/server-cert.pem
certs/client-truststore.p12
```

The run scripts generate these files automatically when missing. To generate them manually:

```bash
./scripts/generate-dev-certs.sh
```

Generated `certs/` and `data/` files are runtime artifacts and should not be committed.

## AI rooms with Ollama

AI rooms require a local Ollama server. The chat server does not start Ollama automatically, so the Java server can still run on machines without Ollama installed.

Optional helper:

```bash
./scripts/run-ollama.sh llama3
```

Manual setup:

```bash
ollama serve
ollama pull llama3
```

Example AI room usage:

```text
LOGIN alice alice
CREATE_AI_ROOM Planning | Summarize availability and propose a common meeting time
JOIN Planning
MSG I can meet Monday morning
AI
```

In this version, the Bot response is triggered manually with `AI`. The room prompt and recent conversation context are sent to Ollama, and the response is written back as `Bot`.

## Fault tolerance

After login, the server sends:

```text
OK TOKEN <token>
```

The client stores the token. If the TCP/TLS connection breaks, the client reconnects and sends:

```text
RESUME <token>
```

The server maps the token back to the existing `ClientSession`, refreshes the expiry, and binds the new socket to the same session. The user remains authenticated and keeps the current room state. `LOGOUT` invalidates the token; `QUIT` only closes the connection.

## Scenario checks

The interactive client includes validation helpers. Type:

```text
TESTS
```

Available helpers:

```text
TEST_RECONNECT
TEST_FAULT_TOLERANCE
TEST_HEARTBEAT
TEST_SLOW_CLIENT
TEST_CONCURRENT
TEST_INVALID_TOKEN
```

Equivalent scenario scripts are also available. Start the server first, then run:

```bash
./scripts/run-scenario.sh reconnect localhost 12345
./scripts/run-scenario.sh invalid-token localhost 12345
./scripts/run-scenario.sh heartbeat localhost 12345
./scripts/run-scenario.sh slow-client localhost 12345
./scripts/run-scenario.sh concurrent localhost 12345
```

## Manual Gradle commands

The scripts are recommended because they handle JDK checks and TLS setup. Manual Gradle commands are:

```bash
./gradlew runServer -Pport=12345
./gradlew runClient -Phost=localhost -Pport=12345
./gradlew runScenario -Pscenario=reconnect -Phost=localhost -Pport=12345
```

Make sure `JAVA_HOME` points to a full Java 21+ JDK before running Gradle manually.

## Project structure

```text
src/main/java/chat/client             Client application and client TLS connection
src/main/java/chat/common             Shared constants
src/main/java/chat/common/security    TLS configuration
src/main/java/chat/server             Server startup and client handling
src/main/java/chat/server/auth        Authentication, users, tokens
src/main/java/chat/server/sessions    Sessions and outbound queues
src/main/java/chat/server/rooms       Normal rooms and AI rooms
src/main/java/chat/server/ai          Ollama integration
src/main/java/chat/server/protocol    Command parsing
src/main/java/chat/server/commands    Authenticated command routing
src/main/java/chat/server/safeStorage Lock-based collection wrappers
src/test/java/chat/tests              Scenario checks
scripts                               Run scripts and certificate generation
```

## Architecture

Detailed architecture, concurrency, security, and fault-tolerance explanations are in:

```text
doc/ARCHITECTURE.md
```