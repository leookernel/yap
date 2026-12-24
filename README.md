# yap

A terminal chat server written in C. Multiple clients connect over TCP,
pick a username, and talk to each other in real time.

## Features

- Multi-client server using `poll()`, with no threads
- Username prompt on connect
- Messages are broadcast to everyone else as `name: text`
- Empty messages are ignored

## Requirements

- GCC or Clang
- macOS or Linux (not tested on Windows)

## Build and run

```
git clone https://github.com/leookernel/yap.git
cd yap
gcc -Wall -Wextra main.c -o yap
./yap
```

The server listens on port 8080. Connect with netcat from another terminal:

```
nc localhost 8080
```

## Status

Work in progress. A dedicated client, join/leave notices, a database,
and user accounts are planned.

Known limitation: TCP message boundaries are not handled yet, so very
long or batched messages may be split or merged.

## License

MIT, see [LICENSE](LICENSE).