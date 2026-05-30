package chat.client;

import chat.common.Constants;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;

public class ClientMain {
    private static volatile String token;
    private static volatile ClientConnection currentConnection;
    private static volatile boolean quitRequested = false;
    private static volatile boolean inputThreadStarted = false;

    public static void main(String[] args) throws IOException {
        String host = args.length > 0 ? args[0] : "localhost";
        int port = args.length > 1 ? Integer.parseInt(args[1]) : Constants.DEFAULT_PORT;

        Reconnector reconnector = new Reconnector(host, port);
        BufferedReader keyboard = new BufferedReader(new InputStreamReader(System.in));

        while (true) {
            try {
                ClientConnection connection = reconnector.connect();
                currentConnection = connection;

                System.out.println(connection.readLine()); // OK WELCOME

                if (!inputThreadStarted) {
                    inputThreadStarted = true;
                    Thread.startVirtualThread(() -> inputLoop(keyboard));
                }

                if (token == null) {
                    printHelpBeforeLogin();
                } else {
                    connection.setSoTimeout(Constants.HEARTBEAT_TIMEOUT_MILLIS);
                    connection.sendLine("RESUME " + token);
                }

                receiveLoop(connection);

            } catch (Exception e) {
                currentConnection = null;
                if (quitRequested) {
                    System.exit(0);
                }
                System.out.println("[client] Server unavailable. Retrying...");
                sleepQuietly(2000);
            }
        }
    }

    private static void inputLoop(BufferedReader keyboard) {
        try {
            String line;
            while ((line = keyboard.readLine()) != null) {
                ClientConnection conn = currentConnection;

                if (conn != null) {
                    try {
                        conn.sendLine(line);
                    } catch (IOException e) {
                        System.out.println("[client] Error: Could not send message. Connection lost.");
                    }
                } else {
                    System.out.println("[client] Cannot send message while disconnected.");
                }

                if (line.equalsIgnoreCase("QUIT")) {
                    quitRequested = true;
                }
            }
        } catch (IOException e) {
            System.out.println("Keyboard read error: " + e.getMessage());
        }
    }

    private static void receiveLoop(ClientConnection connection) throws IOException {
        try {
            String line;
            while ((line = connection.readLine()) != null) {
                if (line.equals("PING")) {
                    connection.sendLine("PONG");
                    continue;
                }

                if (line.startsWith("OK RESUMED")) {
                    System.out.println("[client] Reconnected. Session resumed.");
                    continue;
                }

                if (line.startsWith("OK CURRENT_ROOM ")) {
                    System.out.println("[client] Reconnected. You are still in room " + line.substring("OK CURRENT_ROOM ".length()) + ".");
                    continue;
                }

                if (line.startsWith("OK LOGOUT")) {
                    token = null;
                    System.out.println("[client] Logged out.");
                    printHelpBeforeLogin();
                    continue;
                }

                if (line.startsWith("ERR SESSION_EXPIRED")) {
                    System.out.println("[client] Session expired. Please log in again.");
                    token = null;
                    printHelpBeforeLogin();
                    continue;
                }

                if (line.startsWith("OK TOKEN ")) {
                    token = line.substring("OK TOKEN ".length());
                    connection.setSoTimeout(Constants.HEARTBEAT_TIMEOUT_MILLIS);
                }

                System.out.println(line);
            }

            if (quitRequested) {
                System.exit(0);
            }

            System.out.println("[client] Connection lost. Reconnecting...");
            throw new IOException("Connection closed by remote host");
        } catch (java.net.SocketTimeoutException e) {
            System.out.println("[client] Heartbeat timeout: Server is dead (no PING received). Reconnecting...");
            throw new IOException("Heartbeat timeout expired", e);
        }
    }

    private static void printHelpBeforeLogin() {
        System.out.println("Commands:");
        System.out.println("  LOGIN alice alice");
        System.out.println("  LOGIN bob bob");
        System.out.println("  REGISTER username password");
        System.out.println("  LIST_ROOMS");
        System.out.println("  JOIN Library");
        System.out.println("  MSG hello everyone");
        System.out.println("  CREATE_AI_ROOM AI doodle | Summarize availability and suggest a meeting time");
        System.out.println("  AI");
        System.out.println("  HELP");
        System.out.println("  LOGOUT");
        System.out.println("  QUIT");
    }

    private static void sleepQuietly(long millis) {
        try {
            Thread.sleep(millis);
        } catch (InterruptedException ignored) {
            Thread.currentThread().interrupt();
        }
    }
}
