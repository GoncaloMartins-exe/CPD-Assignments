# CPD Chat Project Skeleton

Java SE 21+ client-server chat system using TCP.

This version uses a simple Gradle build.

## Requirements

- Java 21 or newer
- Gradle installed on your machine

Check:

```bash
java -version
gradle -version
```

## Build

```bash
gradle build
```

## Run the server

In terminal 1:

```bash
gradle runServer -Pport=12345
```

## Run clients

In terminal 2:

```bash
gradle runClient -Phost=localhost -Pport=12345
```

In terminal 3:

```bash
gradle runClient -Phost=localhost -Pport=12345
```

## Example commands inside a client

```text
LOGIN alice alice
LIST_ROOMS
JOIN Library
MSG hello everyone
```

In another client:

```text
LOGIN bob bob
JOIN Library
MSG hi alice
```

## Existing placeholder users

```text
alice / alice
bob / bob
eve / eve
```

## Optional helper scripts

Linux/macOS:

```bash
./scripts/run-server.sh 12345
./scripts/run-client.sh localhost 12345
```

Windows:

```bat
scripts\run-server.bat 12345
scripts\run-client.bat localhost 12345
```

## Project layout

```text
src/main/java/chat/
  server/
  client/
  common/
docs/
scripts/
build.gradle
settings.gradle
```

## Important assignment constraint

Do not use thread-safe collection implementations from `java.util.concurrent`, such as `ConcurrentHashMap`.
Use normal collections protected by your own locks from `java.util.concurrent.locks`.
