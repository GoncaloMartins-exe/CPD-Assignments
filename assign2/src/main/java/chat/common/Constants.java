package chat.common;

public final class Constants {
    public static final int DEFAULT_PORT = 12345;
    public static final int OUTBOUND_QUEUE_CAPACITY = 1000;
    public static final long TOKEN_TTL_SECONDS = 60 * 60;
    public static final int HEARTBEAT_INTERVAL_SECONDS = 15;
    public static final int HEARTBEAT_TIMEOUT_MILLIS = 60000; // 1 minuto

    private Constants() {
    }
}
