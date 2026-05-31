# Architecture

This document explains the architecture of the CPD distributed chat system. It focuses on the design choices that matter for the assignment: client/server distribution, secure communication, virtual-thread concurrency, lock-based synchronization, room broadcast, slow-client isolation, fault tolerance, session recovery, and AI rooms.

The main idea of the system is:

```text
A TCP/TLS socket is only the current communication channel.
A ClientSession is the persistent user state.
A Room is shared chat state.
An OutboundQueue decouples room broadcast from slow socket writes.
```

---

## 1. Distributed system overview

The system is distributed across one server process and multiple client processes. Clients never send messages directly to each other. Every command and every chat message goes through the server.

```mermaid
flowchart LR
    subgraph ClientA[Client process: Alice]
        AMain[ClientMain]
        AConn[ClientConnection / SSLSocket]
        AMain --- AConn
    end

    subgraph ClientB[Client process: Bob]
        BMain[ClientMain]
        BConn[ClientConnection / SSLSocket]
        BMain --- BConn
    end

    subgraph Server[Server process]
        ServerMain[ServerMain / SSLServerSocket]
        HandlerA[ClientHandler for Alice]
        HandlerB[ClientHandler for Bob]
        ChatServer[ChatServer shared services]
        Sessions[SessionManager]
        Rooms[RoomManager]
        Room[Room: Library]
    end

    AConn <-->|TLS over TCP<br/>line protocol| HandlerA
    BConn <-->|TLS over TCP<br/>line protocol| HandlerB

    ServerMain --> HandlerA
    ServerMain --> HandlerB
    HandlerA --> ChatServer
    HandlerB --> ChatServer
    ChatServer --> Sessions
    ChatServer --> Rooms
    Rooms --> Room
```

The server owns the authoritative state:

| State | Owner |
|---|---|
| Registered users | `UserStore` |
| Active sessions | `SessionManager` |
| Chat rooms | `RoomManager` |
| Room members and message history | `Room` |
| Current user connection and outgoing queue | `ClientSession` |

The clients are relatively simple. They connect, authenticate, send commands, receive messages, and reconnect with a token if the connection breaks.

---

## 2. Line-based protocol

The application protocol is text-based. Each client command is sent as one line over the TLS socket.

Examples:

```text
REGISTER john secret
LOGIN alice alice
RESUME <token>
LIST_ROOMS
JOIN Library
MSG Hello everyone
CREATE_AI_ROOM Planning | summarize meeting availability
AI
LEAVE
LOGOUT
QUIT
```

Server responses also use one line at a time:

```text
OK WELCOME
OK TOKEN <token>
OK JOINED Library
OK ROOMS General,Library
MSG Library Alice: Hello everyone
ERR ROOM_REQUIRED Join a room first
```

The protocol is intentionally simple because the assignment is mainly about distributed-system behavior, concurrency, synchronization, secure communication, and fault tolerance.

---

## 3. Main class relationship diagram

```mermaid
classDiagram
    direction LR

    class ServerMain {
        +main(args)
        starts SSLServerSocket
        accepts clients
        starts ClientHandler virtual threads
    }

    class ChatServer {
        -AuthService authService
        -UserStore userStore
        -TokenService tokenService
        -SessionManager sessionManager
        -RoomManager roomManager
        +authService()
        +sessionManager()
        +roomManager()
    }

    class ClientHandler {
        -ChatServer server
        -ProtocolParser parser
        -AuthenticatedCommandRouter router
        +handle(Socket)
        -authenticateOrResume(ConnectionContext)
        -startWriterThread(ClientSession, ConnectionContext)
        -readCommands(ClientSession, ConnectionContext)
    }

    class ConnectionContext {
        -Socket socket
        -BufferedReader in
        -PrintWriter out
        +readLine()
        +writeLine(String)
        +setSoTimeout(int)
        +close()
    }

    class TlsConfig {
        +serverSocketFactory(...)
        +clientSocketFactory(...)
        +configureServerSocket(...)
        +configureClientSocket(...)
    }

    class AuthService {
        -UserStore userStore
        +login(username,password)
        +register(username,password)
    }

    class UserStore {
        -SafeMap users
        +register(username,password)
        +verifyPassword(username,password)
    }

    class UserRecord {
        username
        iterations
        salt
        passwordHash
    }

    class TokenService {
        +createToken()
        +expiryTime()
        +isExpired(Instant)
    }

    class SessionManager {
        -SafeMap sessionsByToken
        -TokenService tokenService
        +createSession(username)
        +resume(token)
        +invalidate(token)
        +cleanupExpiredSessions()
    }

    class ClientSession {
        -String username
        -String token
        -Instant tokenExpiresAt
        -ConnectionContext connection
        -Room currentRoom
        -OutboundQueue outboundQueue
        -Thread writerThread
        +bindConnection(...)
        +markDisconnected()
        +send(String)
        +prependMessage(String)
        +takeOutgoingMessageWithTimeout(...)
        +currentRoom()
        +setCurrentRoom(Room)
        +clearCurrentRoom(Room)
    }

    class OutboundQueue {
        -ArrayDeque queue
        -ReentrantLock lock
        -Condition notEmpty
        +offer(String)
        +offerFirst(String)
        +poll(timeout, unit)
    }

    class ProtocolParser {
        +parse(String)
    }

    class Command {
        +name
        +args
        +rawTail
        +type()
    }

    class CommandType {
        <<enum>>
        LOGIN
        REGISTER
        RESUME
        LIST_ROOMS
        JOIN
        CREATE_AI_ROOM
        AI
        MSG
        LEAVE
        HELP
        LOGOUT
        QUIT
        PONG
    }

    class AuthenticatedCommandRouter {
        -Map handlers
        +dispatch(session, connection, command)
    }

    class RoomManager {
        -SafeMap rooms
        -OllamaClient ollamaClient
        +getOrCreateNormalRoom(name)
        +createAIRoom(name,prompt)
        +listRoomNames()
    }

    class Room {
        -String name
        -List messages
        -Set members
        -ReentrantLock lock
        +join(ClientSession)
        +leave(ClientSession)
        +postUserMessage(...)
        #postBotMessage(String)
        #messagesSnapshot()
        -addAndBroadcast(Message)
    }

    class NormalRoom

    class AIRoom {
        -String prompt
        -OllamaClient ollamaClient
        -ReentrantLock aiLock
        +triggerAI()
        #afterUserMessage(Message)
        -generateBotResponse()
    }

    class Message {
        +author
        +text
        +timestamp
        +format(roomName)
        +asContextLine()
    }

    class OllamaClient {
        +generate(prompt, context)
    }

    class ClientMain {
        +main(args)
        -inputLoop(...)
        -receiveLoop(...)
    }

    class Reconnector {
        -host
        -port
        -SSLSocketFactory socketFactory
        +connect()
    }

    class ClientConnection {
        -SSLSocket socket
        -BufferedReader in
        -PrintWriter out
        +readLine()
        +sendLine(String)
        +close()
    }

    class SafeMap {
        -HashMap map
        -ReentrantReadWriteLock lock
        +get(key)
        +put(key,value)
        +putIfAbsent(key,value)
        +computeIfAbsent(key,supplier)
        +keysSnapshot()
        +valuesSnapshot()
        +remove(key)
    }

    ServerMain --> ChatServer
    ServerMain --> ClientHandler
    ServerMain --> TlsConfig
    ClientHandler --> ConnectionContext
    ClientHandler --> ProtocolParser
    ClientHandler --> AuthenticatedCommandRouter
    ClientHandler --> ClientSession
    ChatServer --> AuthService
    ChatServer --> UserStore
    ChatServer --> TokenService
    ChatServer --> SessionManager
    ChatServer --> RoomManager
    AuthService --> UserStore
    UserStore --> SafeMap
    UserStore --> UserRecord
    SessionManager --> TokenService
    SessionManager --> ClientSession
    SessionManager --> SafeMap
    ClientSession --> ConnectionContext
    ClientSession --> OutboundQueue
    ClientSession --> Room
    AuthenticatedCommandRouter --> Command
    AuthenticatedCommandRouter --> RoomManager
    AuthenticatedCommandRouter --> ClientSession
    ProtocolParser --> Command
    Command --> CommandType
    RoomManager --> SafeMap
    RoomManager --> Room
    Room <|-- NormalRoom
    Room <|-- AIRoom
    Room --> Message
    Room --> ClientSession
    AIRoom --> OllamaClient
    ClientMain --> Reconnector
    Reconnector --> ClientConnection
    ClientConnection --> TlsConfig
```

---

## 4. Class responsibilities

| Class | Main responsibility |
|---|---|
| `ServerMain` | Starts the server, creates the secure server socket, accepts clients, and starts one virtual thread per client connection. |
| `ChatServer` | Central container for shared server services. All clients use the same authentication, session, and room managers. |
| `ClientHandler` | Handles one client connection. It authenticates or resumes a user, starts the writer thread, reads commands, and dispatches them. |
| `ConnectionContext` | Server-side socket wrapper around input/output streams. It hides raw socket handling. |
| `TlsConfig` | Loads keystores/truststores and configures TLS protocol/cipher suites. |
| `AuthService` | High-level login/register service. Delegates storage and password checks to `UserStore`. |
| `UserStore` | Persistent user database. Stores PBKDF2 password hashes, not plaintext passwords. |
| `TokenService` | Generates secure random tokens and expiry times. |
| `SessionManager` | Stores active sessions by token. Supports session creation, resume, invalidation, and cleanup. |
| `ClientSession` | Persistent user state: username, token, current room, active connection, writer thread, and outbound queue. |
| `OutboundQueue` | Bounded lock-based queue used by writer threads to send messages to clients. |
| `ProtocolParser` | Converts raw protocol lines into `Command` objects. |
| `AuthenticatedCommandRouter` | Executes commands after login/resume. Keeps command logic out of `ClientHandler`. |
| `RoomManager` | Stores rooms and creates normal/AI rooms. |
| `Room` | Base room state and behavior: members, history, join/leave, broadcast. |
| `NormalRoom` | Standard chat room with base `Room` behavior. |
| `AIRoom` | Room subclass that generates Bot responses using Ollama. |
| `Message` | Represents one message in the room timeline. |
| `OllamaClient` | Isolates the HTTP call to local Ollama. |
| `ClientMain` | Client entry point. Manages reconnect/receive loop and keyboard input thread. |
| `ClientConnection` | Client-side TLS socket wrapper. |
| `Reconnector` | Creates new `ClientConnection` objects after initial connection or reconnect. |
| `SafeMap` | Custom lock-based wrapper around `HashMap`, used instead of concurrent collections. |

---

## 5. Server program flow

```mermaid
flowchart TD
    A[ServerMain.main] --> B[Create ChatServer]
    B --> C[Create ClientHandler]
    C --> D[TlsConfig.serverSocketFactory]
    D --> E[Create SSLServerSocket]
    E --> F[Configure TLSv1.3 and cipher suites]
    F --> G[serverSocket.accept]
    G --> H[Client connects]
    H --> I[Thread.startVirtualThread]
    I --> J[ClientHandler.handle(socket)]
    G --> G
```

`ServerMain` only performs startup and client acceptance. Once a socket is accepted, the actual client lifecycle belongs to `ClientHandler`.

The important point is that `ChatServer` is created once and shared. This means every client handler uses the same user store, session store, and room store.

---

## 6. Client program flow

```mermaid
flowchart TD
    A[ClientMain.main] --> B[Create Reconnector]
    B --> C[Start input virtual thread]
    C --> D[Reconnect loop]
    D --> E[Reconnector.connect]
    E --> F[ClientConnection creates SSLSocket]
    F --> G[TLS handshake]
    G --> H[Read OK WELCOME]
    H --> I{token exists?}
    I -- yes --> J[Send RESUME token]
    I -- no --> K[Wait for user LOGIN/REGISTER]
    J --> L[receiveLoop]
    K --> L
    L --> M{connection lost?}
    M -- yes --> N[Print reconnecting message]
    N --> D
```

`ClientMain` separates receiving from keyboard input. The main thread keeps the connection alive and reads server messages. A virtual input thread reads user commands and writes them through the current connection.

---

## 7. Thread architecture

The project uses Java virtual threads to keep blocking I/O simple while minimizing thread overhead.

```mermaid
flowchart TD
    subgraph Server[Server process]
        SMain[ServerMain main thread<br/>accepts sockets]
        AReader[Alice ClientHandler virtual thread<br/>reader/control]
        AWriter[Alice writer virtual thread<br/>outbound queue -> socket]
        BReader[Bob ClientHandler virtual thread<br/>reader/control]
        BWriter[Bob writer virtual thread<br/>outbound queue -> socket]
        AIThread[AI virtual thread<br/>Bot response generation]
        Cleanup[Cleanup virtual thread<br/>expired disconnected sessions]
    end

    subgraph AliceClient[Client process: Alice]
        CMain[ClientMain main thread<br/>receive/reconnect loop]
        CInput[Input virtual thread<br/>keyboard -> socket]
    end

    SMain --> AReader
    SMain --> BReader
    AReader --> AWriter
    BReader --> BWriter
```

### Server threads

| Thread | Created by | Code location | Responsibility |
|---|---|---|---|
| Main server thread | JVM | `ServerMain.main` | Create the TLS server socket and accept clients. |
| Client reader/control virtual thread | `ServerMain` | `Thread.startVirtualThread(() -> clientHandler.handle(socket))` | Authenticate/resume one client and read commands from that client. |
| Client writer virtual thread | `ClientHandler` | `startWriterThread` | Send queued messages and heartbeat `PING`s to one client. |
| AI virtual thread | `AIRoom` | `Thread.startVirtualThread(this::generateBotResponse)` | Generate one Bot response for an AI room. |
| Cleanup virtual thread | `ChatServer` | session cleanup loop | Periodically remove expired disconnected sessions. |

### Client threads

| Thread | Created by | Responsibility |
|---|---|---|
| Client main thread | JVM | Connect/reconnect, receive server messages, store token, answer `PING`. |
| Input virtual thread | `ClientMain` | Read keyboard input and send commands through the active connection. |

### Communication by thread

```mermaid
sequenceDiagram
    participant CI as Client input thread
    participant SR as Server reader thread
    participant SW as Server writer thread
    participant CR as Client receive loop

    CI->>SR: command, e.g. MSG hello
    SR->>SW: enqueue response/message
    SW->>CR: output, e.g. MSG Library Alice: hello
```

The same TLS socket supports both directions. The client input thread writes commands; the server reader thread reads them. The server writer thread writes messages; the client receive loop reads them.

---

## 8. Authentication and session creation

```mermaid
sequenceDiagram
    participant Client
    participant Handler as ClientHandler
    participant Parser as ProtocolParser
    participant Auth as AuthService
    participant Users as UserStore
    participant Sessions as SessionManager
    participant Tokens as TokenService
    participant Session as ClientSession

    Client->>Handler: LOGIN alice alice
    Handler->>Parser: parse(line)
    Parser-->>Handler: Command(LOGIN)
    Handler->>Auth: login(alice, alice)
    Auth->>Users: verifyPassword(alice, alice)
    Users-->>Auth: valid
    Auth-->>Handler: success
    Handler->>Sessions: createSession(alice)
    Sessions->>Tokens: createToken()
    Tokens-->>Sessions: random token
    Sessions->>Session: new ClientSession
    Sessions-->>Handler: session
    Handler-->>Client: OK TOKEN token
    Handler->>Handler: startWriterThread(session)
    Handler->>Handler: readCommands(session)
```

After authentication, the token becomes the client's resume credential. The client should not cache the username/password for reconnect. Instead, it stores the server-issued token and sends `RESUME <token>` if the connection breaks.

Passwords are stored persistently in `data/users.txt` using salted PBKDF2 hashes. The file does not contain plaintext passwords.

---

## 9. Session model and fault tolerance

The server does not use the socket as the user's identity. The user's identity and state live in `ClientSession`.

```mermaid
flowchart TD
    Session[ClientSession] --> Username[username]
    Session --> Token[token]
    Session --> Expiry[tokenExpiresAt]
    Session --> CurrentRoom[currentRoom]
    Session --> Connection[current ConnectionContext]
    Session --> Writer[current writerThread]
    Session --> Queue[OutboundQueue]
```

This matters because sockets can fail. If a TCP/TLS connection breaks, the server can keep the session recoverable while the token is valid.

```mermaid
stateDiagram-v2
    [*] --> Connected
    Connected --> Disconnected: socket failure / heartbeat timeout
    Disconnected --> Connected: RESUME valid token
    Connected --> Removed: LOGOUT
    Disconnected --> Removed: token expires / cleanup
    Removed --> [*]
```

### Resume flow

```mermaid
sequenceDiagram
    participant Client
    participant Handler as New ClientHandler
    participant Sessions as SessionManager
    participant Session as Existing ClientSession
    participant Old as Old connection/writer
    participant New as New connection/writer

    Client->>Handler: RESUME token
    Handler->>Sessions: resume(token)
    Sessions->>Session: find existing session
    Sessions-->>Handler: same ClientSession
    Handler-->>Client: OK RESUMED username
    Handler-->>Client: OK CURRENT_ROOM room
    Handler->>Session: bindConnection(newConnection, newWriterThread)
    Session->>Old: close/interrupt old connection/writer
    Session->>New: store active connection/writer
```

`LOGOUT` is different from a broken connection. A broken connection leaves the session recoverable. `LOGOUT` intentionally invalidates the token and removes the session.

---

## 10. Room join and current-room state

When a user joins a room, both the room and the session are updated.

```mermaid
sequenceDiagram
    participant Client
    participant Reader as Server reader thread
    participant Router as AuthenticatedCommandRouter
    participant Manager as RoomManager
    participant Room
    participant Session as ClientSession

    Client->>Reader: JOIN Library
    Reader->>Router: dispatch(command)
    Router->>Manager: getOrCreateNormalRoom(Library)
    Manager-->>Router: Room Library
    Router->>Room: join(session)
    Room->>Room: lock room
    Room->>Room: members.add(session)
    Room->>Room: copy history
    Room->>Room: unlock room
    Room->>Session: setCurrentRoom(Room)
    Room->>Session: send(OK JOINED Library)
    Room->>Session: send(history messages)
    Room->>Room: broadcastSystem([alice enters the room])
```

The room stores the session in its member set. The session stores the room in `currentRoom`. Later, when the user sends `MSG`, the router checks `session.currentRoom()` to decide where to post the message.

---

## 11. Broadcast architecture

Broadcast is the most important concurrency path in the chat system.

```mermaid
flowchart TD
    A[Alice sends MSG hello] --> B[Alice server reader thread]
    B --> C[AuthenticatedCommandRouter]
    C --> D[Room.postUserMessage]
    D --> E[Create Message]
    E --> F[Room.addAndBroadcast]
    F --> G[Lock room]
    G --> H[Add message to room history]
    H --> I[Copy current members]
    I --> J[Unlock room]
    J --> K[AliceSession.send]
    J --> L[BobSession.send]
    J --> M[EveSession.send]
    K --> N[Alice OutboundQueue]
    L --> O[Bob OutboundQueue]
    M --> P[Eve OutboundQueue]
    N --> Q[Alice writer thread]
    O --> R[Bob writer thread]
    P --> S[Eve writer thread]
    Q --> T[Alice socket]
    R --> U[Bob socket]
    S --> V[Eve socket]
```

The room does not write directly to sockets. It only enqueues messages into each member's session queue. Each session's writer thread sends the message later.

This avoids a common distributed-systems problem: a slow or broken client blocking shared progress. If Bob is slow, only Bob's writer thread and queue are affected. Alice, Eve, and the room itself continue normally.

---

## 12. Outbound queue and slow-client isolation

Each `ClientSession` owns an `OutboundQueue`. It is a bounded queue implemented with `ArrayDeque`, `ReentrantLock`, and `Condition`.

```mermaid
sequenceDiagram
    participant Writer as Writer thread
    participant Queue as OutboundQueue
    participant Room as Room/server event
    participant Socket as ConnectionContext

    Writer->>Queue: poll(timeout)
    Queue-->>Writer: queue empty, await Condition
    Room->>Queue: offer(message)
    Queue->>Writer: signal notEmpty
    Writer->>Queue: removeFirst()
    Queue-->>Writer: message
    Writer->>Socket: writeLine(message)
```

The writer thread waits on the queue when there are no messages. When `offer(message)` is called, the queue signals the condition and the writer wakes up.

If the queue becomes full, the oldest message is dropped. This prevents unlimited memory growth when a client stops reading.

```text
Room broadcast -> ClientSession.send -> OutboundQueue.offer -> writer thread -> socket
```

This separation is why slow clients do not bring the system to a crawl.

---

## 13. Heartbeat and communication failure detection

The system uses a simple heartbeat built on top of the existing reader and writer threads.

```mermaid
sequenceDiagram
    participant SW as Server writer thread
    participant Q as OutboundQueue
    participant Client as Client receive loop
    participant SR as Server reader thread

    SW->>Q: poll(heartbeat interval)
    Q-->>SW: no message
    SW->>Client: PING
    Client->>SR: PONG
    SR->>SR: continue, connection alive
```

| Heartbeat action | Thread |
|---|---|
| Send `PING` | Server writer thread |
| Receive `PING` | Client receive loop |
| Send `PONG` | Client receive loop |
| Receive `PONG` | Server reader thread |

The server read loop uses a socket timeout. If no activity arrives in time, the connection is considered broken. The session is then marked disconnected/recoverable instead of being immediately destroyed.

This is important because TCP failures can be silent. Heartbeat makes failure detection more active and predictable.

---

## 14. Secure communication

The project uses Java secure sockets from `javax.net.ssl`.

```mermaid
flowchart TD
    Script[generate-dev-certs.sh] --> KeyStore[server-keystore.p12<br/>private key + certificate]
    Script --> Cert[server-cert.pem]
    Cert --> TrustStore[client-truststore.p12<br/>trusted server certificate]

    KeyStore --> ServerTLS[TlsConfig server side]
    TrustStore --> ClientTLS[TlsConfig client side]

    ServerTLS --> SSLServerSocket[SSLServerSocket]
    ClientTLS --> SSLSocket[SSLSocket]

    SSLSocket <-->|TLSv1.3 + explicit cipher suite| SSLServerSocket
```

Security is split into two layers:

| Layer | Purpose |
|---|---|
| TLS transport layer | Encrypts traffic and authenticates the server certificate. |
| Application authentication layer | Authenticates users with `LOGIN`, `REGISTER`, and `RESUME`. |

The server uses a keystore containing its private key and certificate. The client uses a truststore containing the trusted server certificate. TLSv1.3 and explicit cipher suites are configured on both sides.

TLS protects:

```text
usernames
passwords
tokens
room messages
AI room prompts
chat context sent to the AI integration
```

The project uses server-authenticated TLS, not mutual TLS. The client verifies the server certificate. Users are authenticated separately using the application protocol.

---

## 15. User persistence and password security

`UserStore` persists registered users in a file. Passwords are not stored directly. They are stored using salted PBKDF2 hashes.

```mermaid
flowchart TD
    Register[REGISTER username password] --> Salt[Generate salt]
    Salt --> PBKDF2[PBKDF2WithHmacSHA256]
    PBKDF2 --> Record[UserRecord username + iterations + salt + hash]
    Record --> File[data/users.txt]

    Login[LOGIN username password] --> Load[Load UserRecord]
    Load --> Recompute[Recompute PBKDF2 hash]
    Recompute --> Compare[Compare stored hash]
```

This gives two protections:

| Protection | Explanation |
|---|---|
| In transit | Passwords travel inside TLS. |
| At rest | Passwords are stored as salted PBKDF2 hashes, not plaintext. |

---

## 16. AI room architecture

AI rooms extend normal rooms. They reuse the same room membership, history, and broadcast logic.

```mermaid
flowchart TD
    A[User sends message in AI room] --> B[Room.postUserMessage]
    B --> C[Broadcast user message normally]
    C --> D[AIRoom.afterUserMessage]
    D --> E[Start AI virtual thread]
    E --> F[Acquire aiLock]
    F --> G[recent message snapshot]
    G --> H[OllamaClient.generate(prompt, context)]
    H --> I[postBotMessage]
    I --> J[Broadcast Bot message normally]
    J --> K[Release aiLock]
```

Every user message in an AI room triggers a Bot response. The `AI` command can also manually request another response while already inside an AI room.

`AIRoom` uses `aiLock` so only one Ollama generation runs at a time in the same AI room. This avoids out-of-order Bot responses if several users send messages quickly.

The context sent to Ollama is limited to recent messages, so the prompt does not grow forever.

`OllamaClient` isolates the HTTP integration with local Ollama. If Ollama is unavailable or an error occurs, the room posts an error response from `Bot` instead of crashing the server.

---

## 17. Lock-based synchronization

The assignment forbids using thread-safe Java collection implementations from `java.util.concurrent`. Therefore, the project uses ordinary collections protected by explicit locks.

```mermaid
flowchart TD
    subgraph SafeMaps[SafeMap + ReentrantReadWriteLock]
        Users[UserStore.users]
        Sessions[SessionManager.sessionsByToken]
        Rooms[RoomManager.rooms]
    end

    subgraph RoomLock[Room ReentrantLock]
        Members[Room.members]
        Messages[Room.messages]
    end

    subgraph QueueLock[OutboundQueue ReentrantLock + Condition]
        Queue[ArrayDeque messages]
    end

    subgraph AILock[AIRoom aiLock]
        AI[One Bot generation at a time]
    end
```

| Shared state | Collection | Protection |
|---|---|---|
| Users | `HashMap` inside `SafeMap` | `ReentrantReadWriteLock` |
| Sessions | `HashMap` inside `SafeMap` | `ReentrantReadWriteLock` |
| Rooms | `HashMap` inside `SafeMap` | `ReentrantReadWriteLock` |
| Room members | `HashSet` | `Room` lock |
| Room messages | `ArrayList` | `Room` lock |
| Outgoing messages | `ArrayDeque` | `OutboundQueue` lock + condition |
| AI generation order | no collection | `AIRoom.aiLock` |

The important synchronization decisions are:

```text
Room lock protects room membership and history.
Session/queue locks protect per-user outgoing delivery state.
SafeMap protects users, sessions, and rooms.
AI lock protects Bot-generation ordering.
```

---

## 18. Race-condition prevention examples

### Duplicate registration

`UserStore.register` uses `SafeMap.putIfAbsent`. This prevents two clients from registering the same username at the same time.

```text
Client A tries REGISTER john
Client B tries REGISTER john
Only one putIfAbsent succeeds.
```

### Duplicate AI room creation

`RoomManager.createAIRoom` also uses `putIfAbsent`. This prevents two clients from creating the same AI room concurrently.

### Room broadcast

`Room.addAndBroadcast` copies the recipient list under the room lock, then releases the lock before enqueueing messages. This prevents concurrent modification errors and avoids holding the room lock during slow operations.

---

## 19. Scenario checks

The interactive client exposes only real chat commands. Additional practical scenario checks live under `src/test/java/chat/tests/ScenarioChecks.java` and are executed through scripts.

```mermaid
flowchart LR
    Server[Run server normally] --> Scenario[Run scenario script]
    Scenario --> Checks[ScenarioChecks]
    Checks --> ClientClasses[Reconnector + ClientConnection]
    ClientClasses --> Server
```

Available scenario checks:

```text
reconnect
invalid-token
heartbeat
slow-client
concurrent
```

These checks use the real TLS client networking classes. They are not extra chat commands; they are practical ways to verify the behavior required by the assignment.

| Scenario | What it checks |
|---|---|
| `reconnect` | Login, join a room, break connection, reconnect with token, and resume same room. |
| `invalid-token` | Server rejects an invalid resume token. |
| `heartbeat` | Missing `PONG` leads to connection timeout. |
| `slow-client` | A slow/non-reading client does not block other clients. |
| `concurrent` | Several clients can join/send concurrently without corrupting room state. |

---

## 20. Main distributed-computing concepts in this project

| Concept | How the project implements it |
|---|---|
| Client-server distribution | Clients are separate processes communicating with a central server over TCP/TLS. |
| Secure communication | TLSv1.3 with explicit cipher suites and server certificate validation. |
| Authentication | Users log in/register through the application protocol. |
| Session recovery | Server-issued tokens allow reconnect without resending credentials. |
| Separation of connection and state | `ConnectionContext` is temporary; `ClientSession` is persistent. |
| Concurrency | Java virtual threads handle blocking socket I/O. |
| Synchronization | Shared state is protected with `ReentrantLock`, `Condition`, and `ReentrantReadWriteLock`. |
| Slow-client isolation | Per-session outbound queues decouple room broadcast from socket writes. |
| Failure detection | Heartbeat `PING`/`PONG` and socket timeouts detect dead connections. |
| Fault tolerance | Disconnected sessions remain recoverable until token expiry. |
| Resource cleanup | Expired disconnected sessions are periodically removed. |
| AI integration | AI rooms call local Ollama and post responses as the `Bot` user. |

---

## 21. End-to-end example

A complete normal chat flow looks like this:

```mermaid
sequenceDiagram
    participant Alice as Alice client
    participant Server as ClientHandler
    participant Auth as AuthService/UserStore
    participant Sessions as SessionManager
    participant Rooms as RoomManager/Room
    participant Bob as Bob client

    Alice->>Server: LOGIN alice alice
    Server->>Auth: verify credentials
    Auth-->>Server: valid
    Server->>Sessions: createSession(alice)
    Server-->>Alice: OK TOKEN token

    Alice->>Server: JOIN Library
    Server->>Rooms: getOrCreateNormalRoom(Library)
    Rooms-->>Alice: OK JOINED Library
    Rooms-->>Bob: MSG Library System: [alice enters the room]

    Alice->>Server: MSG Hello
    Server->>Rooms: postUserMessage
    Rooms-->>Alice: MSG Library Alice: Hello
    Rooms-->>Bob: MSG Library Alice: Hello
```

A reconnect flow looks like this:

```mermaid
sequenceDiagram
    participant Client
    participant Server
    participant Session as Existing ClientSession

    Client--xServer: connection breaks
    Server->>Session: mark disconnected/recoverable
    Client->>Server: new TLS connection
    Client->>Server: RESUME token
    Server->>Session: bind new connection
    Server-->>Client: OK RESUMED username
    Server-->>Client: OK CURRENT_ROOM Library
```

This summarizes the core architecture: secure client/server communication, persistent user sessions, virtual-thread concurrency, room broadcast through outbound queues, and token-based fault tolerance.
