package chat.server.ai;

import chat.server.rooms.Message;

import java.io.IOException;
import java.net.URI;
import java.net.http.HttpClient;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;
import java.util.List;
import java.util.stream.Collectors;

public class OllamaClient {

    private final String endpoint;
    private final HttpClient httpClient;

    public OllamaClient(String endpoint) {
        this.endpoint = endpoint;
        this.httpClient = HttpClient.newHttpClient();
    }

    public String generate(String prompt, List<Message> context) {

        String transcript = context.stream().map(Message::asContextLine).collect(Collectors.joining("\n"));

        String fullPrompt = """
                Previous conversation:
                %s

                User prompt:
                %s
                """.formatted(transcript, prompt);

        String escapedPrompt = escapeJson(fullPrompt);

        String requestBody = """
                {
                    "model": "llama3",
                    "system": "You are an assistant in a chat room.",
                    "prompt": "%s",
                    "stream": false
                }
                """.formatted(escapedPrompt);

        try {

            HttpRequest request = HttpRequest.newBuilder()
                    .uri(URI.create(endpoint + "/api/generate"))
                    .header("Content-Type", "application/json")
                    .POST(HttpRequest.BodyPublishers.ofString(requestBody))
                    .build();

            HttpResponse<String> response = httpClient.send(request, HttpResponse.BodyHandlers.ofString());

            if (response.statusCode() != 200) {
                throw new RuntimeException("Ollama API error: " + response.statusCode() + "\n" + response.body());
            }

            return extractResponse(response.body());

        } catch (IOException | InterruptedException e) {
            throw new RuntimeException("Failed to call Ollama API", e);
        }
    }

    private String escapeJson(String text) {
        return text
                .replace("\\", "\\\\")
                .replace("\"", "\\\"")
                .replace("\n", "\\n")
                .replace("\r", "\\r");
    }

    private String extractResponse(String json) {

        String marker = "\"response\":\"";

        int start = json.indexOf(marker);

        if (start == -1) {
            throw new RuntimeException("No response field in JSON");
        }

        start += marker.length();

        int end = start;

        while (end < json.length()) {

            // stop at unescaped quote
            if (json.charAt(end) == '"' &&
                    json.charAt(end - 1) != '\\') {
                break;
            }

            end++;
        }

        String result = json.substring(start, end);

        // unescape basic JSON escapes
        return result
                .replace("\\n", "\n")
                .replace("\\\"", "\"")
                .replace("\\\\", "\\");
    }
}