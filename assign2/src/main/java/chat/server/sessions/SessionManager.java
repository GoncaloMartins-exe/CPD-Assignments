package chat.server.sessions;

import chat.server.auth.TokenService;
import chat.server.safeStorage.SafeMap;

import java.util.Optional;

public class SessionManager {
    private final SafeMap<String, ClientSession> sessionsByToken = new SafeMap<>();
    private final TokenService tokenService;

    public SessionManager(TokenService tokenService) {
        this.tokenService = tokenService;
    }

    public ClientSession createSession(String username) {
        String token = tokenService.createToken();
        ClientSession session = new ClientSession(username, token, tokenService.expiryTime());
        sessionsByToken.put(token, session);
        return session;
    }

    public Optional<ClientSession> resume(String token) {
        Optional<ClientSession> session = sessionsByToken.get(token);

        if (session.isEmpty()) {
            return Optional.empty();
        }

        ClientSession value = session.get();
        if (tokenService.isExpired(value.tokenExpiresAt())) {
            sessionsByToken.remove(token);
            return Optional.empty();
        }

        value.refreshTokenExpiry(tokenService.expiryTime());
        return Optional.of(value);
    }

    public void cleanupExpiredSessions() {
        long now = System.currentTimeMillis();
        // TTL segundos para milissegundos
        long maxIdleMillis = chat.common.Constants.TOKEN_TTL_SECONDS * 1000;

        // 1. Tiramos uma "fotografia" de todos os tokens atuais (thread-safe)
        for (String token : sessionsByToken.keysSnapshot()) {

            // 2. Vamos buscar a sessão correspondente a este token
            sessionsByToken.get(token).ifPresent(session -> {

                // 3. Verificamos se está offline há demasiado tempo
                if (!session.isConnected() && session.getDisconnectedTimestamp() > 0) {
                    long idleTime = now - session.getDisconnectedTimestamp();

                    if (idleTime > maxIdleMillis) {
                        System.out.println("[server] Session expired and removed due to inactivity: " + session.username());

                        // Garante que a sessão fantasma sai da sala
                        session.currentRoom().ifPresent(room -> room.leave(session));

                        // 4. Removemos definitivamente a sessão do SafeMap
                        sessionsByToken.remove(token);
                    }
                }
            });
        }
    }
}
