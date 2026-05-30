# Architecture

This document explains the main design of the CPD distributed chat system. It focuses on the parts that matter most for the assignment: client/server distribution, secure sockets, virtual-thread concurrency, room broadcast, session recovery, failure detection, and lock-based synchronization.

## 1. General distributed architecture

The system is split into one server process and multiple client processes. Clients do not communicate directly with each other. Every command and every chat message goes through the server.

```mermaid
flowchart LR
    C1[Client process: Alice] <-->|TLS over TCP| S[Server process]
    C2[Client process: Bob] <-->|TLS over TCP| S
    C3[Client process: Eve] <-->|TLS over TCP| S

    S --> AUTH[Authentication]
    S --> SESS[SessionManager]
    S --> ROOMS[RoomManager]
    ROOMS --> R1[Normal rooms]
    ROOMS --> R2[AI rooms]
```

The protocol is line-based. Each command is sent as one line through a TLS socket.

Examples:

```text
LOGIN alice alice
JOIN Library
MSG Hello everyone
RESUME <token>
CREATE_AI_ROOM Planning | summarize availability
```

The most important architectural idea is:

```text
A socket is temporary.
A ClientSession is the persistent user state.
```

A TCP/TLS connection can break. The user should not lose their state when that happens. The server keeps user state in `ClientSession` objects and lets the client reconnect using a server-issued token.

## 2. Main class relationships

```mermaid
classDiagram
    direction LR

    class ServerMain {
        +main(args)
        starts SSLServerSocket
        accepts clients
    }

    class ChatServer {
        -AuthService authService
        -UserStore userStore
        -TokenService tokenService
        -SessionManager sessionManager
        -RoomManager roomManager
    }

    class ClientHandler {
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
        +login(username,password)
        +register(username,password)
    }

    class UserStore {
        -SafeMap users
        +register(username,password)
        +verifyPassword(username,password)
    }

    class TokenService {
        +createToken()
        +expiryTime()
        +isExpired(Instant)
    }

    class SessionManager {
        -SafeMap sessionsByToken
        +createSession(username)
        +resume(token)
        +invalidate(token)
        +cleanupExpiredSessions()
    }

    class ClientSession {
        -username
        -token
        -tokenExpiresAt
        -ConnectionContext connection
        -Room currentRoom
        -OutboundQueue outboundQueue
        -Thread writerThread
        +bindConnection(...)
        +send(String)
        +takeOutgoingMessageWithTimeout(...)
        +currentRoom()
    }

    class OutboundQueue {
        -ArrayDeque queue
        -ReentrantLock lock
        -Condition notEmpty
        +offer(String)
        +poll(timeout, unit)
        +offerFirst(String)
    }

    class AuthenticatedCommandRouter {
        +dispatch(session, connection, command)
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

    class RoomManager {
        -SafeMap rooms
        +getOrCreateNormalRoom(name)
        +createAIRoom(name,prompt)
        +listRoomNames()
    }

    class Room {
        -List messages
        -Set members
        +join(ClientSession)
        +leave(ClientSession)
        +postUserMessage(...)
        -addAndBroadcast(Message)
    }

    class NormalRoom

    class AIRoom {
        -prompt
        -OllamaClient ollamaClient
        -ReentrantLock aiLock
        +triggerAI()
        -generateBotResponse()
    }

    class Message {
        +author
        +text
        +timestamp
        +format(roomName)
        +asContextLine()
    }

    class ClientMain {
        +main(args)
        -inputLoop(...)
        -receiveLoop(...)
    }

    class Reconnector {
        +connect()
    }

    class ClientConnection {
        +readLine()
        +sendLine(String)
        +close()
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
    SessionManager --> TokenService
    SessionManager --> ClientSession
    ClientSession --> ConnectionContext
    ClientSession --> OutboundQueue
    ClientSession --> Room
    AuthenticatedCommandRouter --> Command
    AuthenticatedCommandRouter --> RoomManager
    ProtocolParser --> Command
    RoomManager --> Room
    Room <|-- NormalRoom
    Room <|-- AIRoom
    Room --> Message
    Room --> ClientSession
    AIRoom --> OllamaClient
    ClientMain --> Reconnector
    Reconnector --> ClientConnection
```

### Class purpose summary

| Class | Responsibility |
|---|---|
| `ServerMain` | Starts the TLS server socket and accepts clients. |
| `ChatServer` | Central service container shared by all client handlers. |
| `ClientHandler` | Handles one accepted client connection. Authenticates/resumes, starts the writer thread, and reads commands. |
| `ConnectionContext` | Server-side wrapper around socket input/output. |
| `TlsConfig` | Loads keystores/truststores and configures TLS. |
| `AuthService` | Login and registration service. |
| `UserStore` | Persistent user storage and password verification. |
| `TokenService` | Generates secure session tokens and expiry times. |
| `SessionManager` | Stores `token -> ClientSession` and supports resume/invalidation/cleanup. |
| `ClientSession` | Persistent user state: username, token, current room, current connection, writer thread, outbound queue. |
| `OutboundQueue` | Lock-based bounded queue used by writer threads. |
| `AuthenticatedCommandRouter` | Executes commands after authentication. |
| `RoomManager` | Stores rooms and creates normal/AI rooms. |
| `Room` | Shared room state: members, history, join/leave, broadcast. |
| `AIRoom` | Room subclass that starts Bot response generation. |
| `ClientMain` | Client entry point, reconnect loop, receive loop, keyboard input thread. |
| `ClientConnection` | Client-side TLS socket wrapper. |
| `Reconnector` | Creates new `ClientConnection` objects when connecting/reconnecting. |

## 3. Server program flow

```mermaid
flowchart TD
    A[ServerMain.main] --> B[Create ChatServer]
    B --> C[Create ClientHandler]
    C --> D[TlsConfig.serverSocketFactory]
    D --> E[Create SSLServerSocket]
    E --> F[Configure TLSv1.3 and cipher suites]
    F --> G[serverSocket.accept]
    G --> H[Client connects]
    H --> I[Start virtual thread]
    I --> J[ClientHandler.handle(socket)]
    G --> G
```

`ServerMain` only performs startup and accepting connections. It does not process chat commands directly. When a client connects, it starts a virtual thread that runs `ClientHandler.handle(socket)`.

`ChatServer` is created once and shared by all `ClientHandler` instances. This is important because all clients must use the same users, sessions, and rooms.

## 4. Client program flow

```mermaid
flowchart TD
    A[ClientMain.main] --> B[Create Reconnector]
    B --> C[Start input virtual thread]
    C --> D[Reconnect loop]
    D --> E[Reconnector.connect]
    E --> F[ClientConnection creates SSLSocket]
    F --> G[TLS handshake]
    G --> H[Read server welcome]
    H --> I{token exists?}
    I -- yes --> J[Send RESUME token]
    I -- no --> K[Wait for user LOGIN/REGISTER]
    J --> L[receiveLoop]
    K --> L
    L --> M{connection lost?}
    M -- yes --> D
```

The client has a reconnect loop. If a token is available, it tries to resume the previous session after reconnecting.

## 5. Thread architecture

The project uses Java virtual threads to keep blocking I/O simple while reducing thread overhead.

```mermaid
flowchart TD
    subgraph Server[Server process]
        A[ServerMain main thread<br/>accepts sockets]
        B[Alice ClientHandler virtual thread<br/>reader/control]
        C[Alice writer virtual thread<br/>outbound queue -> socket]
        D[Bob ClientHandler virtual thread<br/>reader/control]
        E[Bob writer virtual thread<br/>outbound queue -> socket]
        F[AI virtual thread<br/>Bot response]
    end

    subgraph ClientA[Client process]
        G[ClientMain main thread<br/>receive/reconnect loop]
        H[Input virtual thread<br/>keyboard -> socket]
    end

    A --> B
    A --> D
    B --> C
    D --> E
```

### Server threads

| Thread | Created by | Code location | Responsibility |
|---|---|---|---|
| Main server thread | JVM | `ServerMain.main` | Create TLS server, accept connections. |
| Client reader/control thread | `ServerMain` | `Thread.startVirtualThread(() -> clientHandler.handle(socket))` | Authenticate/resume client and read commands. |
| Client writer thread | `ClientHandler` | `startWriterThread` | Send queued messages and heartbeat `PING`s. |
| AI thread | `AIRoom` | `Thread.startVirtualThread(this::generateBotResponse)` | Generate a Bot response. |
| Cleanup thread | `ChatServer` | session cleanup loop | Remove expired disconnected sessions. |

### Client threads

| Thread | Created by | Responsibility |
|---|---|---|
| Client main thread | JVM | Connect/reconnect, receive server messages, answer `PING`, store token. |
| Input virtual thread | `ClientMain` | Read keyboard input and send commands through the active connection. |

The communication direction is:

```mermaid
sequenceDiagram
    participant CI as Client input thread
    participant SR as Server reader thread
    participant SW as Server writer thread
    participant CR as Client receive loop

    CI->>SR: user command, e.g. MSG hello
    SR->>SW: enqueue server response/message
    SW->>CR: server output, e.g. MSG Library alice: hello
```

## 6. Authentication and session creation

```mermaid
sequenceDiagram
    participant Client
    participant Handler as ClientHandler
    participant Auth as AuthService
    participant Users as UserStore
    participant Sessions as SessionManager
    participant Tokens as TokenService
    participant Session as ClientSession

    Client->>Handler: LOGIN alice alice
    Handler->>Auth: login(alice, alice)
    Auth->>Users: verifyPassword(alice, alice)
    Users-->>Auth: valid
    Auth-->>Handler: success
    Handler->>Sessions: createSession(alice)
    Sessions->>Tokens: createToken()
    Tokens-->>Sessions: token
    Sessions->>Session: new ClientSession
    Sessions-->>Handler: session
    Handler-->>Client: OK TOKEN token
    Handler->>Handler: startWriterThread
    Handler->>Handler: readCommands
```

After authentication, the session token is the key used to find the session again later. The client does not need to store the password after login.

## 7. Session recovery and fault tolerance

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

A broken TCP/TLS connection does not immediately delete the user state. The server marks the session as disconnected/recoverable, and the client can resume using `RESUME <token>` while the token is valid.

`LOGOUT` is different from a broken connection. `LOGOUT` invalidates the token and removes the session intentionally.

## 8. Room broadcast flow

```mermaid
flowchart TD
    A[Alice sends MSG hello] --> B[Alice server reader thread]
    B --> C[AuthenticatedCommandRouter]
    C --> D[Room.postUserMessage]
    D --> E[Create Message]
    E --> F[Room.addAndBroadcast]
    F --> G[Lock room]
    G --> H[Add message to history]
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
```

The room does not write directly to sockets. It only enqueues messages into each member's `ClientSession`. Each session's writer thread sends the message later.

This design matters because socket writes can block. If the room wrote directly to sockets, one slow client could freeze the whole room. With outbound queues, a slow client only affects its own queue and writer thread.

## 9. Outbound queue and writer thread

```mermaid
sequenceDiagram
    participant Writer as Writer thread
    participant Queue as OutboundQueue
    participant Room as Room / server event
    participant Socket as ConnectionContext

    Writer->>Queue: poll(timeout)
    Queue-->>Writer: queue empty, wait on Condition
    Room->>Queue: offer(message)
    Queue->>Writer: signal notEmpty
    Writer->>Queue: removeFirst()
    Queue-->>Writer: message
    Writer->>Socket: writeLine(message)
```

`OutboundQueue` is implemented with:

```text
ArrayDeque
ReentrantLock
Condition notEmpty
```

The writer thread waits using `poll(timeout, unit)`. When another thread calls `offer(message)`, the queue adds the message and signals the condition. The writer wakes up and sends the message.

The queue is bounded. If the queue is full, the oldest message is dropped. This prevents slow clients from causing unbounded memory growth.

## 10. Heartbeat and broken-connection detection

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

Heartbeat is implemented using existing reader/writer threads:

| Action | Thread |
|---|---|
| Send `PING` | Server writer thread |
| Receive `PING` | Client receive loop |
| Send `PONG` | Client receive loop |
| Receive `PONG` | Server reader thread |

The server read loop uses a socket timeout. If the client stops responding, the server closes the connection and the session can be resumed later if the token is still valid.

## 11. AI room flow

```mermaid
flowchart TD
    A[User sends message in AI room] --> B[Room.postUserMessage]
    B --> C[Broadcast user message normally]
    C --> D[AIRoom.afterUserMessage]
    D --> E[Start AI virtual thread]
    E --> F[Acquire aiLock]
    F --> G[recentMessagesSnapshot]
    G --> H[OllamaClient.generate via local HTTP API]
    H --> I[postBotMessage]
    I --> J[Broadcast Bot message normally]
    J --> K[Release aiLock]
```

AI rooms reuse the normal room broadcast system. Every user message in an AI room triggers a Bot response. The `AI` command can also manually request another Bot response while already inside an AI room. `AIRoom` limits the context sent to Ollama to recent messages so prompts do not grow without bound. The `aiLock` prevents multiple AI calls from running at the same time in the same room, avoiding out-of-order Bot responses.

## 12. Secure communication

```mermaid
flowchart TD
    Script[generate-dev-certs.sh] --> KeyStore[server-keystore.p12]
    Script --> Cert[server-cert.pem]
    Cert --> TrustStore[client-truststore.p12]

    KeyStore --> ServerTLS[TlsConfig server side]
    TrustStore --> ClientTLS[TlsConfig client side]

    ServerTLS --> SSLServerSocket[SSLServerSocket]
    ClientTLS --> SSLSocket[SSLSocket]

    SSLSocket <-->|TLSv1.3 + explicit cipher suite| SSLServerSocket
```

TLS protects usernames, passwords, tokens, room messages, AI room prompts, and chat context in transit.

The project uses server-authenticated TLS. The client verifies the server certificate using the truststore. Users are authenticated separately at the application level through `LOGIN` and `RESUME`.

## 13. Shared-state synchronization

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

The project avoids Java concurrent collection implementations such as `ConcurrentHashMap`, `BlockingQueue`, and `CopyOnWriteArrayList`. Instead, it uses ordinary Java collections protected by locks:

| Shared state | Protection |
|---|---|
| Users | `SafeMap` with `ReentrantReadWriteLock` |
| Sessions | `SafeMap` with `ReentrantReadWriteLock` |
| Rooms | `SafeMap` with `ReentrantReadWriteLock` |
| Room members/history | `Room` lock |
| Outbound queue | `OutboundQueue` lock and condition |
| AI generation order | `AIRoom.aiLock` |

## 14. Scenario checks

The normal interactive client only includes the real chat commands. Additional scenario checks live under `src/test/java/chat/tests/ScenarioChecks.java` and are run through scripts.

They reuse the real client networking classes (`Reconnector` and `ClientConnection`) so they exercise the same TLS connection and line protocol as the interactive client.

```mermaid
flowchart LR
    Server[Run server normally] --> Scenario[Run scenario script]
    Scenario --> Check[ScenarioChecks]
    Check --> ClientClasses[Reconnector + ClientConnection]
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

These are not additional chat commands. They are practical ways to verify fault tolerance and concurrency behavior while keeping `ClientMain` clean.
