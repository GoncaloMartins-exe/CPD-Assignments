package chat.client;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.PrintWriter;
import java.net.Socket;


// TODO change this to secure socket
public class ClientConnection implements AutoCloseable {
    private final Socket socket;
    private final BufferedReader in;
    private final PrintWriter out;

    public ClientConnection(String host, int port) throws IOException {
        this.socket = new Socket(host, port);
        this.in = new BufferedReader(new InputStreamReader(socket.getInputStream()));
        this.out = new PrintWriter(socket.getOutputStream(), true);
    }

    public void setSoTimeout(int timeoutMs) throws java.net.SocketException {
        this.socket.setSoTimeout(timeoutMs);
    }

    public String readLine() throws IOException {
        return in.readLine();
    }

    public void sendLine(String line) throws IOException {
        out.println(line);
        if (out.checkError()) {
            throw new IOException("Write failed: connection lost.");
        }
    }

    @Override
    public void close() {
        try {
            socket.close();
        } catch (IOException ignored) {
        }
    }
}
