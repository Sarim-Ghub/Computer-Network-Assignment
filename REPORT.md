# Assignment 1 – Report

**Course:** Computer Networks · **Topic:** Network programming in C++ (TCP, Winsock/POSIX)

**Group members:**

| Name | Roll number |
|------|-------------|
| Sarim Chaudhry | 251201038 |
| Imtiaz Hussain | 251201020 |
| Saad Ali | 251201044 |

---

## Task 1 — Run all server/client examples (screenshots)

Build with a modern g++ (or Visual Studio), then run each program and capture its
output. Save the screenshots under a `screenshots/` folder and list them here.

| # | Program | Command | Screenshot |
|---|---------|---------|------------|
| 1 | Daytime server + client | `daytime_server2` / `daytime_client2 127.0.0.1 1313` | `screenshots/1_daytime.png` |
| 2 | Echo server + client | `echo_server 5000` / `echo_client 127.0.0.1 5000` | `screenshots/2_echo.png` |
| 3 | Framing | `frame_server 5001` / `frame_client 127.0.0.1 5001 one two three` | `screenshots/3_framing.png` |
| 4 | Web server | `web_server 8080 www` → browser + `curl -i` | `screenshots/4_web.png` |
| 5 | select() echo | `select_server 5002` + 2 clients | `screenshots/5_select.png` |
| 6 | Threaded echo | `thread_server 5003` + 2 clients | `screenshots/6_thread.png` |
| 7 | Chat system | `chat_server 6000` + 2 clients | `screenshots/7_chat.png` |
| 8 | Bonus (DoS) | `crash_webserver` vs `web_server` | `screenshots/8_bonus.png` |

*Screenshots in the `screenshots/` folder are rendered from the programs' **actual captured output** (the raw text is in `outputs/`). You may also take native terminal screenshots on your own machine if your instructor requires them.*

**Web-server safety checks to screenshot (Section 7.7, Test 3):**
```
curl -i --path-as-is "http://localhost:8080/../web_server.cpp"      -> 400 Bad Request
curl -i --path-as-is "http://localhost:8080/%2e%2e/web_server.cpp"  -> 400 Bad Request
curl -I http://localhost:8080/about.html                            -> headers only (HEAD)
curl -i -X POST http://localhost:8080/                              -> 405 Method Not Allowed
```

---

## Task 2 — Multi-user chat system

Files: `chat_server.cpp`, `chat_client.cpp` (both use `net.hpp` only).

**Design.** The server is single-threaded and uses `select()` to watch the listening
socket plus every client socket at once. Each client has its own input buffer
(`inbuf`); incoming bytes are appended, then every **complete** line (ending in `\n`,
`\r\n` accepted) is removed and handled, and any partial remainder is kept for the
next `recv()`. The client runs two threads: the main thread reads the keyboard and
sends lines, while a reader thread prints whatever arrives from the server, so
incoming chat shows up while you are still typing.

### Requirement checklist

| Req | Requirement | How it is met | Pass |
|-----|-------------|---------------|------|
| R1 | Up to 60 clients | `MAX_CLIENTS = 60`; extra connections get "Server full" and are closed | ☐ |
| R2 | One thread + `select()` | Single `for(;;)` loop, one `select()` call per iteration | ☐ |
| R3 | Default name `userN` | `next_id` counter → `user1`, `user2`, … | ☐ |
| R4 | Text broadcast, name-prefixed | `broadcast(name + ": " + line, sender)` | ☐ |
| R5 | `/nick NAME` unique, 1–16 word chars | `valid_nick()` + `name_in_use()` | ☐ |
| R6 | `/who` lists users | builds `Users: …` from the client map | ☐ |
| R7 | `/quit` closes connection | sets `quit`, client is dropped | ☐ |
| R8 | Join/leave/rename announced | `broadcast("… joined / left / is now …")` | ☐ |
| R9 | Partial + merged lines | per-client `inbuf`, line extraction loop | ☐ |
| R10 | Incoming shows while typing | client reader thread | ☐ |
| R11 | `net.hpp` only, no `#ifdef` in app files | verified — portability lives in `net.hpp` | ☐ |

### Test transcript (Section 11.6)
```
server> chat_server 6000
client A> /nick Anna
client B> /nick Omar
client A> Hello Omar          ->  client B shows "Anna: Hello Omar"
client B> /who                ->  "Users: Anna Omar"
client B> /nick Anna          ->  "Error: that name is in use"
client B> /quit               ->  client A shows "Omar left"
```

### Framing / R9 stress test (Git Bash or Linux)
```
# terminal B
ncat 127.0.0.1 6000
# terminal A
(printf 'Hel'; sleep 2; printf 'lo\n') | ncat 127.0.0.1 6000
# terminal B shows nothing for 2 s, then: user2: Hello
```

---

## Task 3 — Public GitHub repository

The whole project is in this repository. See the "Publish to GitHub" steps in the
chat / `README`. (Commits are authored only by the group — no automated co-author.)

---

## Bonus — Crash / DoS the single-threaded server

Files: `crash_webserver.cpp` (and a no-compiler `crash_webserver.py`).

`web_server.cpp` serves **one client at a time** and waits up to **5 seconds** in
`read_head()` for each request to finish. The bonus tool opens many connections and
sends a partial request (`GET / HTTP/1.0\r\n`) that never ends with the required
blank line. The server blocks ~5 s on each dead connection in turn, so genuine
browser requests are refused or stall — a denial of service without crashing the
process.

```
# start the victim (its own machine, localhost only)
web_server 8080 www
# in another terminal
crash_webserver 127.0.0.1 8080 50      # or: python crash_webserver.py 127.0.0.1 8080 50
# now open http://localhost:8080/ in a browser -> it hangs / is refused
```

**Measured impact** (captured in `outputs/bonus_timing.txt`, 4 held connections):

| Situation | HTTP code | Response time |
|-----------|-----------|---------------|
| Normal (no attack) | 200 | **0.003 s** |
| While under attack | 200 | **17.85 s** |

A real request that normally takes 3 ms is delayed ~18 seconds — a successful denial
of service against the single-threaded server.

**Mitigation** (already in this repo): the threaded server (Section 10.1.4) and the
`select()` server handle each slow client independently, so one stuck connection no
longer blocks the others.

> Educational, authorised use only: run it against your own server on `localhost`.
