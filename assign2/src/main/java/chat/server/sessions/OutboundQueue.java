package chat.server.sessions;

import java.util.ArrayDeque;
import java.util.concurrent.locks.Condition;
import java.util.concurrent.locks.ReentrantLock;

public class OutboundQueue {
    private final ReentrantLock lock = new ReentrantLock();
    private final Condition notEmpty = lock.newCondition();

    private final ArrayDeque<String> queue = new ArrayDeque<>();
    private final int capacity;

    public OutboundQueue(int capacity) {
        this.capacity = capacity;
    }

    public void offer(String message) {
        lock.lock();
        try {
            if (queue.size() >= capacity) {
                queue.removeFirst();
            }

            queue.addLast(message);
            notEmpty.signal();
        } finally {
            lock.unlock();
        }
    }

    public void offerFirst(String message) {
        lock.lock();
        try {
            queue.addFirst(message);
            notEmpty.signal();
        } finally {
            lock.unlock();
        }
    }

    public String take() throws InterruptedException {
        lock.lock();
        try {
            while (queue.isEmpty()) {
                notEmpty.await();
            }

            return queue.removeFirst();
        } finally {
            lock.unlock();
        }
    }

    public String poll(long timeout, java.util.concurrent.TimeUnit unit) throws InterruptedException {
        lock.lock();
        try {
            long nanos = unit.toNanos(timeout);
            while (queue.isEmpty()) {
                if (nanos <= 0) return null;
                nanos = notEmpty.awaitNanos(nanos);
            }
            return queue.removeFirst();
        } finally {
            lock.unlock();
        }
    }
}
