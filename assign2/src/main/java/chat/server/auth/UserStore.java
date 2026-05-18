package chat.server.auth;

import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.HexFormat;
import java.util.Optional;

import chat.server.safeStorage.SafeMap;

public class UserStore {
    private final SafeMap<String, UserRecord> users = new SafeMap<>();

    public UserStore() {
        // Placeholder users. Replace with file persistence or registration.
        register("alice", "alice");
        register("bob", "bob");
        register("eve", "eve");
    }

    public boolean register(String username, String password) {
        if (users.containsKey(username)) {
            return false;
        }

        users.put(username, new UserRecord(username, hash(password)));
        return true;
    }

    public Optional<UserRecord> find(String username) {
        return users.get(username);
    }

    public boolean verifyPassword(String username, String password) {
        return find(username)
                .map(user -> user.passwordHash().equals(hash(password)))
                .orElse(false);
    }

    private static String hash(String password) {
        try {
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            byte[] bytes = digest.digest(password.getBytes(StandardCharsets.UTF_8));
            return HexFormat.of().formatHex(bytes);
        } catch (NoSuchAlgorithmException e) {
            throw new IllegalStateException("SHA-256 unavailable", e);
        }
    }
}
