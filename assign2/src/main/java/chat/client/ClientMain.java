package chat.client;

import chat.common.Constants;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;

public class ClientMain {
    private static volatile String token;

    public static void main(String[] args) throws IOException {
        String host = args.length > 0 ? args[0] : "localhost";
        int port = args.length > 1 ? Integer.parseInt(args[1]) : Constants.DEFAULT_PORT;

        Reconnector reconnector = new Reconnector(host, port);
        BufferedReader keyboard = new BufferedReader(new InputStreamReader(System.in));

        while (true) {
            try (ClientConnection connection = reconnector.connect()) {
                System.out.println(connection.readLine());

                if (token == null) {
                    printHelpBeforeLogin();
                } else {
                    connection.sendLine("RESUME " + token);
                }

                Thread receiver = Thread.startVirtualThread(() -> receiveLoop(connection));
                inputLoop(connection, keyboard);
                receiver.join();
            } catch (Exception e) {
                System.out.println("Disconnected. Reconnecting soon...");
                sleepQuietly(1000);
            }
        }
    }

    private static void inputLoop(ClientConnection connection, BufferedReader keyboard) throws IOException {
        String line;
        while ((line = keyboard.readLine()) != null) {
            connection.sendLine(line);

            if (line.equalsIgnoreCase("QUIT")) {
                System.exit(0);
            }
        }
    }

    private static void receiveLoop(ClientConnection connection) {
        try {
            String line;
            while ((line = connection.readLine()) != null) {
                System.out.println(line);

                if (line.startsWith("OK TOKEN ")) {
                    token = line.substring("OK TOKEN ".length());
                }
            }
        } catch (IOException ignored) {
            // Reconnect loop in main will handle this.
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
