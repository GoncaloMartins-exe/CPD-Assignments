package chat.server.rooms;

import chat.server.ai.OllamaClient;

import java.util.List;
import java.util.concurrent.locks.ReentrantLock;

public class AIRoom extends Room {
    private final String prompt;
    private final OllamaClient ollamaClient;
    private final ReentrantLock aiLock = new ReentrantLock();

    public AIRoom(String name, String prompt, OllamaClient ollamaClient) {
        super(name);
        this.prompt = prompt;
        this.ollamaClient = ollamaClient;
    }

    public void triggerAI() {
        Thread.startVirtualThread(this::generateBotResponse);
    }

    private void generateBotResponse() {
        aiLock.lock();

        try {
            List<Message> context = recentMessagesSnapshot(10);
            String response = ollamaClient.generate(prompt, context);
            postBotMessage(response);
        } catch (Exception e) {
            postBotMessage("I couldn't generate a response right now. Try again later");
            e.printStackTrace();
        } finally {
            aiLock.unlock();
        }
    }
}
