package chat.client;

public class Reconnector {
    private final String host;
    private final int port;

    public Reconnector(String host, int port) {
        this.host = host;
        this.port = port;
    }

    public ClientConnection connect() throws java.io.IOException {
        return new ClientConnection(host, port);
    }
}
