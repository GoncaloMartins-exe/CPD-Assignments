# CPD Assignment 2 — Secure Distributed Chat

Java SE 21 client/server chat system using TCP protected with SSL/TLS, authenticated users, chat rooms, AI-room hooks, virtual threads, lock-based synchronization, session tokens, and reconnect support.

This project was built for the CPD 2025/2026 Distributed Systems assignment.

## Main features

- Secure client/server communication using `SSLServerSocket` and `SSLSocket`.
- Explicit TLS configuration: `TLSv1.3` with fixed cipher suites.
- Server certificate and client truststore generation using `keytool`.
- User login and registration.
- User persistence in `data/users.txt`.
- Passwords stored as salted PBKDF2 hashes, not plaintext.
- Token-based sessions for reconnecting without storing credentials on the client.
- Normal chat rooms and AI rooms.
- Per-session outbound queues so slow clients do not block the whole room.
- Java virtual threads for low-overhead blocking I/O.
- Custom lock-based collections and synchronization using `java.util.concurrent.locks`.
- Basic heartbeat behavior with `PING` / `PONG`.

## Requirements

- Java SE 21 or newer.
- Gradle.
- A JDK installation that includes `keytool`.

Check your setup:

```bash
java -version
gradle -version
keytool -help
```

## Running the project

From the `assign2/` folder.

### Linux/macOS

Terminal 1:

```bash
./scripts/run-server.sh 12345
```

Terminal 2:

```bash
./scripts/run-client.sh localhost 12345
```

Terminal 3, optional second client:

```bash
./scripts/run-client.sh localhost 12345
```

### Windows

```bat
scripts\run-server.bat 12345
scripts\run-client.bat localhost 12345
```

## TLS certificate generation

The run scripts automatically generate development certificates if they are missing.

Manual generation:

```bash
./scripts/generate-dev-certs.sh
```

Generated files:

```text
certs/server-keystore.p12
certs/server-cert.pem
certs/client-truststore.p12
```

The server uses the keystore. The client uses the truststore. These generated files are runtime artifacts and should not be committed.

## Default users

On first run, the server creates default users if `data/users.txt` does not exist:

```text
alice / alice
bob / bob
eve / eve
```

Registered users are persisted in:

```text
data/users.txt
```

Each record is stored as:

```text
username:iterations:salt:password_hash
```

## Commands

### Before authentication

```text
LOGIN <username> <password>
REGISTER <username> <password>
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
LEAVE
HELP
LOGOUT
QUIT
```

## Example session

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
MSG Library Alice: Hello everyone!
MSG Library System: [bob enters the room]
MSG Library Bob: Hi Alice!
```

## AI rooms

Create an AI room with:

```text
CREATE_AI_ROOM AI doodle | Summarize availability and suggest a meeting time
JOIN AI doodle
MSG I can meet Monday morning
```

The current AI integration class is `OllamaClient`. In this version, it may still contain placeholder behavior depending on the branch state. The architecture is already prepared so that `AIRoom` sends the room prompt and message history to the AI client and broadcasts the response as user `Bot`.

## Reconnect and sessions

After login, the server sends:

```text
OK TOKEN <token>
```

The client stores this token. If the connection breaks, the client can reconnect and send:

```text
RESUME <token>
```

The server then retrieves the existing `ClientSession`, refreshes the token expiry, and rebinds the new socket to that session. This allows the user to remain associated with the same room without typing the password again.

`LOGOUT` invalidates the session token and removes the session. `QUIT` closes the connection but does not intentionally invalidate the token.

## Project structure

```text
src/main/java/chat/client
    ClientMain
    ClientConnection
    Reconnector

src/main/java/chat/common
    Constants
    security/TlsConfig

src/main/java/chat/server
    ServerMain
    ChatServer
    ClientHandler
    ConnectionContext

src/main/java/chat/server/auth
    AuthService
    UserStore
    UserRecord
    TokenService
    AuthResult

src/main/java/chat/server/sessions
    SessionManager
    ClientSession
    OutboundQueue

src/main/java/chat/server/rooms
    RoomManager
    Room
    NormalRoom
    AIRoom
    Message

src/main/java/chat/server/protocol
    ProtocolParser
    Command
    CommandType
    ProtocolWriter

src/main/java/chat/server/commands
    AuthenticatedCommandRouter

src/main/java/chat/server/safeStorage
    SafeMap
    SafeList
    SafeSet
```

## Documentation

The detailed architecture and distributed-systems explanation is in:

```text
doc/ARCHITECTURE.md
```

It includes Mermaid diagrams for class relationships, thread architecture, command flow, broadcast flow, TLS setup, synchronization, and fault-tolerance behavior.

## Useful Gradle commands

```bash
gradle build
gradle runServer -Pport=12345
gradle runClient -Phost=localhost -Pport=12345
gradle printRunHelp
```

## Known limitations / team integration notes

- Full Ollama HTTP integration may still be completed separately.
- Heartbeat exists at a basic protocol level with `PING` and `PONG`, but stronger failure detection and message replay can still be improved.
- Message replay after reconnect is not a full sequence-number-based delivery protocol yet.
- The project uses server-authenticated TLS, not mutual TLS. Users are authenticated at the application level with `LOGIN` / `RESUME`.
