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
}
