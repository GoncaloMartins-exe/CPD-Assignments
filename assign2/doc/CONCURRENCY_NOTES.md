# Concurrency Notes

Rules to follow:

1. Do not use `ConcurrentHashMap` or other thread-safe Java concurrent collection implementations.
2. Protect normal `HashMap`, `ArrayList`, and `HashSet` using locks.
3. Never write to a socket while holding a room lock.
4. Use snapshots of room members before broadcasting.
5. Each client session should have an outbound queue.
6. Slow clients should only fill/drop their own outbound queue.
7. Use virtual threads for client handlers and socket writer loops.
8. Use a separate `aiLock` per AI room to avoid overlapping LLM calls.
