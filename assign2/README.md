# CPD Assignment 2 — Secure Distributed Chat

Java SE 21 client/server chat system for the CPD 2025/2026 Distributed Systems assignment.

The project implements an authenticated chat server with secure TCP/TLS communication, multiple chat rooms, AI rooms backed by a local Ollama process, virtual-thread concurrency, lock-based synchronization, slow-client protection, and token-based recovery after broken connections.

## Implemented assignment requirements

| Assignment topic | Implementation in this project |
|---|---|
| TCP client/server chat | The server accepts multiple clients over TCP secured with TLS. |
| Java SE 21+ | The project is written for Java 21 or newer and uses virtual threads. |
| Authentication | Users authenticate with `LOGIN`, can register with `REGISTER`, and can reconnect with `RESUME`. |
| User persistence | Registered users are stored in `data/users.txt`. |
| Password security | Passwords are stored with salted PBKDF2 hashes, not plaintext. |
| Secure channels | Server uses `SSLServerSocket`; client uses `SSLSocket`; TLSv1.3 and cipher suites are explicitly configured. |
| Chat rooms | Users can list rooms, join existing rooms, and create normal rooms by joining a new room name. |
| Room timeline | Messages are formatted with room and sender information. |
| Immediate message delivery | Each authenticated session has a writer thread that sends queued messages even if the user is idle. |
| AI rooms | `CREATE_AI_ROOM <room> | <prompt>` creates an AI room; `AI` manually requests a Bot response through Ollama. |
| Concurrency safety | Shared structures use ordinary Java collections protected by locks. |
| No forbidden concurrent collections | The project avoids `ConcurrentHashMap`, `BlockingQueue`, `CopyOnWriteArrayList`, and similar concurrent collection implementations. |
| Slow-client protection | Per-session outbound queues prevent slow clients from blocking room broadcasts. |
| Fault tolerance | Broken connections can be resumed using server-issued tokens. |
| Token-based reconnect | The client stores a token instead of storing the user password. |
| Token expiry / cleanup | Sessions expire and disconnected expired sessions are cleaned up. |

## Requirements

- Java SE 21 or newer **JDK**. A JRE is not enough because the project must be compiled with `javac`.
- `keytool`, included with the JDK, for generating the development TLS certificate files.
- Gradle wrapper is used by the provided scripts. The scripts first check that a full Java 21+ JDK is available.
- Optional for AI rooms: Ollama running locally.

Check Java, the compiler, and `keytool`:

```bash
java -version
javac -version
keytool -help
```

If the scripts report that `javac` is missing, install a Java 21 JDK. On Ubuntu/Debian:

```bash
sudo apt install openjdk-21-jdk
```

The run scripts automatically set `JAVA_HOME` from the `javac` found on your `PATH` and then launch Gradle with that JDK. This avoids Gradle selecting a broken Java runtime path such as a JRE without the compiler.

## Running the project with scripts

Run commands from the `assign2/` directory.

### 1. Start the server

```bash
./scripts/run-server.sh 12345
```

The script automatically checks for a Java 21 JDK, sets `JAVA_HOME`, generates development TLS certificates if they are missing, and then runs the Gradle `runServer` task.

Expected output includes:

```text
Secure chat server listening on port 12345
TLS protocols=[TLSv1.3], cipherSuites=[TLS_AES_128_GCM_SHA256, TLS_AES_256_GCM_SHA384]
```

### 2. Start clients

In another terminal:

```bash
./scripts/run-client.sh localhost 12345
```

Start a second client in another terminal:

```bash
./scripts/run-client.sh localhost 12345
```

### 3. Example normal chat flow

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

Example output:

```text
MSG Library System: [alice enters the room]
MSG Library alice: Hello everyone!
MSG Library System: [bob enters the room]
MSG Library bob: Hi Alice!
```

## Windows scripts

From the `assign2\` directory:

```bat
scripts\run-server.bat 12345
scripts\run-client.bat localhost 12345
```

## Commands

### Before authentication

```text
REGISTER <username> <password>
LOGIN <username> <password>
RESUME <token>
HELP
QUIT
```

### After authentication

```text
LIST_ROOMS
JOIN <roomName>
CREATE_AI_ROOM <roomName> | <prompt>
MSG <message>
AI
LEAVE
HELP
LOGOUT
QUIT
```

| Command | Meaning |
|---|---|
| `REGISTER <username> <password>` | Creates a new user and persists it in `data/users.txt`. |
| `LOGIN <username> <password>` | Authenticates and returns a session token. |
| `RESUME <token>` | Reconnects to an existing session if the token is valid. |
| `LIST_ROOMS` | Lists available rooms. |
| `JOIN <roomName>` | Enters a room. If it does not exist, a normal room is created. |
| `CREATE_AI_ROOM <roomName> | <prompt>` | Creates an AI room with an instruction prompt. |
| `MSG <message>` | Sends a message to the current room. In AI rooms, messages are included in the context used by the next `AI` request. |
| `AI` | Manually requests another Bot response while inside an AI room. |
| `LEAVE` | Leaves the current room. |
| `HELP` | Prints available commands. |
| `LOGOUT` | Invalidates the current token and ends the session. |
| `QUIT` | Closes the client connection without intentionally invalidating the token. |

## Default users

On first server run, if `data/users.txt` does not exist, the server creates:

```text
alice / alice
bob / bob
eve / eve
```

New registrations are persisted in:

```text
data/users.txt
```

Stored format:

```text
username:iterations:salt:password_hash
```

Plaintext passwords are not stored.

## TLS certificates

The project uses server-authenticated TLS.

Generated files:

```text
certs/server-keystore.p12
certs/server-cert.pem
certs/client-truststore.p12
```

The server uses the keystore. The client uses the truststore.

The run scripts create these files automatically when missing. Manual generation:

```bash
./scripts/generate-dev-certs.sh
```

Generated certificate files are runtime artifacts and should not be committed.

## AI rooms with Ollama

AI rooms use a local Ollama HTTP endpoint.

The normal server script does not start Ollama automatically, because the server should still run on machines without Ollama, Docker, or sudo access. To prepare Ollama for AI rooms, use the optional helper script:

```bash
./scripts/run-ollama.sh llama3
```

On Windows:

```bat
scripts\run-ollama.bat llama3
```

The script starts `ollama serve` in the background if needed and pulls the selected model if it is missing. You can also do the same manually:

```bash
ollama serve
ollama pull llama3
```

Then create and use an AI room:

```text
LOGIN alice alice
CREATE_AI_ROOM Planning | Summarize the availability suggestions and propose a common meeting time
JOIN Planning
MSG I can meet Monday morning
AI
```

AI rooms keep the same room timeline as normal rooms. When a user types `AI` inside an AI room, the server sends the room prompt plus recent conversation context to Ollama. The response is written back to the same room under the username `Bot`.

The default model is `llama3`. It can be changed with a JVM system property if needed:

```bash
./gradlew runServer -Dchat.ollama.model=<model-name>
```

The `AI` command can also receive an optional custom prompt tail, which is used only for that request.

## Fault tolerance and reconnect

After login, the server returns:

```text
OK TOKEN <token>
```

The client stores this token. If the TCP/TLS connection breaks, the client reconnects and sends:

```text
RESUME <token>
```

The server retrieves the existing `ClientSession`, refreshes the token expiry, and binds the new socket to the same session. The user remains authenticated and keeps the current room state.

`LOGOUT` invalidates the token. `QUIT` closes the client connection but does not intentionally invalidate the token.

## Scenario checks

The interactive client includes `TEST_*` validation helpers for quick manual checks. Type `TESTS` inside the client to list them:

```text
TESTS
TEST_RECONNECT
TEST_FAULT_TOLERANCE
TEST_HEARTBEAT
TEST_SLOW_CLIENT
TEST_CONCURRENT
TEST_INVALID_TOKEN
```

The same kind of validation can also be run through scenario scripts under `src/test/java/chat/tests` and `scripts/scenarios`.

Start the server first:

```bash
./scripts/run-server.sh 12345
```

Then run a scenario check in another terminal:

```bash
./scripts/run-scenario.sh reconnect localhost 12345
./scripts/run-scenario.sh invalid-token localhost 12345
./scripts/run-scenario.sh heartbeat localhost 12345
./scripts/run-scenario.sh slow-client localhost 12345
./scripts/run-scenario.sh concurrent localhost 12345
```

Shortcut scripts are also available:

```bash
./scripts/scenarios/reconnect.sh
./scripts/scenarios/invalid-token.sh
./scripts/scenarios/heartbeat.sh
./scripts/scenarios/slow-client.sh
./scripts/scenarios/concurrent.sh
```

These scenario checks exercise reconnect, heartbeat timeout, slow-client behavior, concurrent clients, and invalid token handling.

## Manual Gradle commands

The scripts are the recommended way to run the project. They use the Gradle wrapper when available, but first check that a full Java 21+ JDK is installed and set `JAVA_HOME` from the `javac` found on your `PATH`. This avoids Gradle accidentally selecting a broken Java runtime without a compiler. If you prefer running Gradle manually, first make sure `JAVA_HOME` points to a full JDK 21+ and then use:

```bash
./gradlew runServer -Pport=12345
./gradlew runClient -Phost=localhost -Pport=12345
./gradlew runScenario -Pscenario=reconnect -Phost=localhost -Pport=12345
```

## Project structure

```text
src/main/java/chat/client           Client application and client TLS connection
src/main/java/chat/common           Shared constants
src/main/java/chat/common/security  TLS configuration
src/main/java/chat/server           Server startup and connection handling
src/main/java/chat/server/auth      Authentication, users, tokens
src/main/java/chat/server/sessions  Sessions and outbound queues
src/main/java/chat/server/rooms     Normal rooms and AI rooms
src/main/java/chat/server/ai        Ollama integration
src/main/java/chat/server/protocol  Command parsing
src/main/java/chat/server/commands  Authenticated command routing
src/main/java/chat/server/safeStorage Lock-based collection wrappers
src/test/java/chat/tests            Scenario checks
scripts                             Run scripts and certificate generation
```

## Architecture documentation

The main architecture explanation is in:

```text
doc/ARCHITECTURE.md
```
