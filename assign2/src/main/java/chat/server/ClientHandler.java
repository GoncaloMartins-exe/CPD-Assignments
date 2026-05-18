package chat.server;

import chat.server.auth.AuthResult;
import chat.server.protocol.Command;
import chat.server.protocol.ProtocolParser;
import chat.server.rooms.Room;
import chat.server.sessions.ClientSession;

import java.io.IOException;
import java.net.Socket;
import java.util.Optional;

public class ClientHandler {
    private final ChatServer server;
    private final ProtocolParser parser = new ProtocolParser();

    public ClientHandler(ChatServer server) {
        this.server = server;
    }

    public void handle(Socket socket) {
        try (ConnectionContext connection = new ConnectionContext(socket)) {
            connection.writeLine("OK WELCOME");

            ClientSession session = authenticateOrResume(connection);
            if (session == null) {
                return;
            }

            startWriterThread(session, connection);

            readCommands(session, connection);
        } catch (IOException e) {
            System.out.println("Connection ended: " + e.getMessage());
        }
    }

    private ClientSession authenticateOrResume(ConnectionContext connection) throws IOException {
        while (!connection.isClosed()) {
            String line = connection.readLine();
            if (line == null) {
                return null;
            }

            Command command = parser.parse(line);

            switch (command.name()) {
                case "LOGIN" -> {
                    if (command.args().size() < 2) {
                        connection.writeLine("ERR Usage: LOGIN username password");
                        continue;
                    }

                    String username = command.args().get(0);
                    String password = command.args().get(1);

                    AuthResult result = server.authService().login(username, password);
                    if (!result.success()) {
                        connection.writeLine("ERR " + result.message());
                        continue;
                    }

                    ClientSession session = server.sessionManager().createSession(username);
                    connection.writeLine("OK TOKEN " + session.token());
                    return session;
                }

                case "REGISTER" -> {
                    if (command.args().size() < 2) {
                        connection.writeLine("ERR Usage: REGISTER username password");
                        continue;
                    }

                    AuthResult result = server.authService().register(command.args().get(0), command.args().get(1));
                    connection.writeLine(result.success() ? "OK REGISTERED" : "ERR " + result.message());
                }

                case "RESUME" -> {
                    if (command.args().isEmpty()) {
                        connection.writeLine("ERR Usage: RESUME token");
                        break;
                    }

                    String token = command.args().get(0);
                    Optional<ClientSession> resumed = server.sessionManager().resume(token);

                    if (resumed.isPresent()) {
                        ClientSession session = resumed.get();

                        connection.writeLine("OK RESUMED");

                        session.currentRoom().ifPresent(room -> {
                            connection.writeLine("OK JOINED " + room.name());
                        });

                        return session;
                    } else {
                        connection.writeLine("ERR SESSION_EXPIRED"); //Token expirou ou é inválido
                    }
                }

                default -> connection.writeLine("ERR Please LOGIN, REGISTER, or RESUME first");
            }
        }

        return null;
    }

    private void startWriterThread(ClientSession session, ConnectionContext connection) {
        Thread writer = Thread.startVirtualThread(() -> {
            try {
                while (!connection.isClosed() && !Thread.currentThread().isInterrupted()) {
                    String message = session.takeOutgoingMessage();

                    if (Thread.currentThread().isInterrupted()) {
                        session.prependMessage(message);
                        break;
                    }

                    connection.writeLine(message);
                }
            } catch (InterruptedException ignored) {
                Thread.currentThread().interrupt();
            }
        });

        session.bindConnection(connection, writer);
    }

    private void readCommands(ClientSession session, ConnectionContext connection) throws IOException {
        while (!connection.isClosed()) {
            String line = connection.readLine();
            if (line == null) {
                break;
            }

            Command command = parser.parse(line);

            switch (command.name()) {
                case "LIST_ROOMS" -> connection.writeLine("OK ROOMS " + String.join(",", server.roomManager().listRoomNames()));

                case "JOIN" -> {
                    if (command.rawTail().isBlank()) {
                        connection.writeLine("ERR Usage: JOIN roomName");
                        break;
                    }

                    session.currentRoom().ifPresent(room -> room.leave(session));
                    Room room = server.roomManager().getOrCreateNormalRoom(command.rawTail());
                    room.join(session);
                }

                case "CREATE_AI_ROOM" -> {
                    String[] parts = command.rawTail().split("\\|", 2);
                    if (parts.length < 2) {
                        connection.writeLine("ERR Usage: CREATE_AI_ROOM roomName | prompt");
                        break;
                    }

                    String roomName = parts[0].trim();
                    String prompt = parts[1].trim();

                    boolean created = server.roomManager().createAIRoom(roomName, prompt);
                    connection.writeLine(created ? "OK AI_ROOM_CREATED " + roomName : "ERR Room already exists");
                }

                case "MSG" -> {
                    if (command.rawTail().isBlank()) {
                        connection.writeLine("ERR Usage: MSG text");
                        break;
                    }

                    Optional<Room> room = session.currentRoom();
                    if (room.isEmpty()) {
                        connection.writeLine("ERR Join a room first");
                        break;
                    }

                    room.get().postUserMessage(session, command.rawTail());
                }

                case "LEAVE" -> {
                    session.currentRoom().ifPresent(room -> room.leave(session));
                    connection.writeLine("OK LEFT");
                }

                case "QUIT" -> {
                    connection.writeLine("OK BYE");
                    return;
                }

                default -> connection.writeLine("ERR Unknown command");
            }
        }
    }
}
