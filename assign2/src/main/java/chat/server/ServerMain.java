package chat.server;

import chat.common.Constants;

import java.io.IOException;
import java.net.ServerSocket;
import java.net.Socket;

public class ServerMain {
    public static void main(String[] args) throws IOException {
        int port = args.length > 0 ? Integer.parseInt(args[0]) : Constants.DEFAULT_PORT;

        ChatServer server = new ChatServer();
        ClientHandler clientHandler = new ClientHandler(server);

        try (ServerSocket serverSocket = new ServerSocket(port)) {
            System.out.println("Chat server listening on port " + port);

            while (true) {
                Socket socket = serverSocket.accept();
                Thread.startVirtualThread(() -> clientHandler.handle(socket));
            }
        }
    }
}
