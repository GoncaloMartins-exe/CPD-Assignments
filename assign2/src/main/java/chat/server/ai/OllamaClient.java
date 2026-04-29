package chat.server.ai;

import chat.server.rooms.Message;

import java.util.List;
import java.util.stream.Collectors;

public class OllamaClient {
    private final String endpoint;

    public OllamaClient(String endpoint) {
        this.endpoint = endpoint;
    }

    public String generate(String prompt, List<Message> context) {
        // TODO:
        // Use Java SE HttpClient to call local Ollama, for example:
        // http://localhost:11434/api/generate
        //
        // Keep this method synchronized by the AIRoom's aiLock, not globally.
        //
        // Placeholder response for now:
        String transcript = context.stream()
                .map(Message::asContextLine)
                .collect(Collectors.joining("\n"));

        return "Placeholder AI response. Prompt length=" + prompt.length()
                + ", context chars=" + transcript.length()
                + ", endpoint=" + endpoint;
    }
}
