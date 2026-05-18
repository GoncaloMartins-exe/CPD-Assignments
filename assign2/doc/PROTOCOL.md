# Protocol Sketch

## Before authentication

```text
REGISTER username password
LOGIN username password
RESUME token
```

## After authentication

```text
LIST_ROOMS
JOIN roomName
CREATE_AI_ROOM roomName | prompt
MSG message text
LEAVE
QUIT
```

## Server responses

```text
OK ...
ERR ...
MSG roomName author: text
```

This is intentionally simple. You can improve it by adding escaping, JSON-like framing, or length-prefixing.
