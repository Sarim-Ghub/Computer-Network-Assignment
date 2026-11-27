# Computer Networks – Assignment 1

Network programming in C++ (Windows + Linux) from the *Network Programming in C++*
lab manual. One portable socket layer (`net.hpp`) is shared by every program, so the
same source compiles on both systems.

## Contents

| File | Tutorial | What it is |
|------|----------|------------|
| `net.hpp` | 3 | Portable socket layer (RAII `Socket`, `Runtime`, `tcp_listen`, `tcp_connect`, framing) |
| `hello.cpp` | Setup | Compiler test |
| `daytime_server.cpp` / `daytime_client.cpp` | 1 / 2 | Daytime service (raw `#ifdef` version) |
| `daytime_server2.cpp` / `daytime_client2.cpp` | 3 | Daytime again, using `net.hpp` |
| `echo_server.cpp` / `echo_client.cpp` | 4 | TCP echo (one client at a time) |
| `web_server.cpp` + `www/` | 5 | Static HTTP/1.0 web server with a path-traversal check |
| `frame_server.cpp` / `frame_client.cpp` | 6 | Length-prefixed message framing |
| `thread_server.cpp` | 8 | Echo server, one `std::thread` per client |
| `select_server.cpp` | 9 | Echo server, one thread + `select()` for many clients |
| **`chat_server.cpp` / `chat_client.cpp`** | **Assignment** | **Multi-user chat system (R1–R11)** |
| `crash_webserver.cpp` / `.py` | Bonus | Slow-loris DoS against the single-threaded server |

## Build

> **Toolchain:** you need a **modern** compiler — **g++ 9 or later** (MinGW-w64 /
> MSYS2 UCRT64, *not* the old mingw.org g++ 6), or **Visual Studio 2019/2022**.
> The code uses `<filesystem>` and `std::thread`, which old MinGW does not ship.

### Windows (MinGW-w64)
```
build.bat
```
Binaries land in `bin\`.

### Linux / MSYS2 / Git Bash
```
./build.sh
```

### CMake (Windows or Linux)
```
cmake -S . -B build
cmake --build build
```

### Visual Studio
Follow Section 2.5 of the manual: one Empty Project per `.cpp`, set the C++
standard to ISO C++17, add `$(SolutionDir)` to the include path, link `ws2_32.lib`.

## Run (quick tour)

```
# Daytime            (port 1313)
bin/daytime_server2            ;  bin/daytime_client2 127.0.0.1 1313
# Echo               (port 5000)
bin/echo_server 5000           ;  bin/echo_client 127.0.0.1 5000
# Web server         (port 8080) -> open http://localhost:8080/
bin/web_server 8080 www
# Framing            (port 5001)
bin/frame_server 5001          ;  bin/frame_client 127.0.0.1 5001 one two three
# select echo        (port 5000)
bin/select_server 5000
# CHAT (assignment)  (port 6000)
bin/chat_server 6000
bin/chat_client 127.0.0.1 6000     # run 2+ clients in separate terminals
```

Test tools: `ncat HOST PORT` (Nmap), `telnet`, `curl.exe`, a web browser.

## Chat commands
```
/nick NAME   change your name (1–16 letters, digits or _, must be unique)
/who         list everyone online
/quit        leave
```

See `REPORT.md` for the requirement-by-requirement checklist and the bonus write-up.
