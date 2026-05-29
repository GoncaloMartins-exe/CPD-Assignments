package chat.server;

import chat.server.ai.OllamaClient;
import chat.server.auth.AuthService;
import chat.server.auth.TokenService;
import chat.server.auth.UserStore;
import chat.server.rooms.RoomManager;
import chat.server.sessions.SessionManager;

public class ChatServer {
    private final TokenService tokenService = new TokenService();
    private final UserStore userStore = new UserStore();

    private final AuthService authService = new AuthService(userStore);
    private final SessionManager sessionManager = new SessionManager(tokenService);
    private final RoomManager roomManager = new RoomManager(new OllamaClient("http://localhost:11434"));

    public ChatServer() {
        // Cria o agendador em background
        java.util.concurrent.ScheduledExecutorService cleanupExecutor =
                java.util.concurrent.Executors.newSingleThreadScheduledExecutor(r -> {
                    Thread t = new Thread(r, "SessionCleanupTask");
                    t.setDaemon(true); // Esta thread não vai afetar o servidor ao fechar
                    return t;
                });

        // Executa a limpeza do SessionManager a cada 30 segundos
        cleanupExecutor.scheduleAtFixedRate(
                () -> {
                    try {
                        sessionManager.cleanupExpiredSessions();
                    } catch (Exception e) {
                        System.err.println("[server] Erro ao limpar sessões: " + e.getMessage());
                    }
                },
                30, 30, java.util.concurrent.TimeUnit.SECONDS
        );
    }

    public AuthService authService() {
        return authService;
    }

    public SessionManager sessionManager() {
        return sessionManager;
    }

    public RoomManager roomManager() {
        return roomManager;
    }
}
