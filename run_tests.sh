#!/usr/bin/env bash
# run_tests.sh - start each server, drive a client, and capture real output.
# Run from the project folder after building (binaries in ./bin).
cd "$(dirname "$0")"
mkdir -p outputs
BIN=./bin
NCAT="/c/Program Files (x86)/Nmap/ncat.exe"

echo "==> 1. Daytime (port 1313)"
"$BIN/daytime_server2.exe" 1313 > outputs/daytime_server.txt 2>&1 &
DS=$!; sleep 1
"$BIN/daytime_client2.exe" 127.0.0.1 1313 > outputs/daytime_client.txt 2>&1
sleep 1; kill $DS 2>/dev/null

echo "==> 2. Echo (port 5000)"
"$BIN/echo_server.exe" 5000 > outputs/echo_server.txt 2>&1 &
ES=$!; sleep 1
printf 'hello world\nsecond line\n' | "$BIN/echo_client.exe" 127.0.0.1 5000 > outputs/echo_client.txt 2>&1
sleep 1; kill $ES 2>/dev/null

echo "==> 3. Framing (port 5001)"
"$BIN/frame_server.exe" 5001 > outputs/frame_server.txt 2>&1 &
FS=$!; sleep 1
"$BIN/frame_client.exe" 127.0.0.1 5001 one two three > outputs/frame_client.txt 2>&1
sleep 1; kill $FS 2>/dev/null

echo "==> 4. Web server (port 8080)"
"$BIN/web_server.exe" 8080 www > outputs/web_server.txt 2>&1 &
WS=$!; sleep 1
{
  echo '### curl -i http://localhost:8080/';            curl.exe -s -i http://localhost:8080/
  echo; echo '### curl -I http://localhost:8080/about.html'; curl.exe -s -I http://localhost:8080/about.html
  echo; echo '### curl -i http://localhost:8080/missing.html'; curl.exe -s -i http://localhost:8080/missing.html
  echo; echo '### curl -i -X POST http://localhost:8080/';     curl.exe -s -i -X POST http://localhost:8080/
  echo; echo '### path traversal (must be 400):'; curl.exe -s -i --path-as-is "http://localhost:8080/../web_server.cpp"
} > outputs/web_client.txt 2>&1
sleep 1; kill $WS 2>/dev/null

echo "==> 5. select() echo (port 5002)"
"$BIN/select_server.exe" 5002 > outputs/select_server.txt 2>&1 &
SS=$!; sleep 1
printf 'from client A\n' | "$BIN/echo_client.exe" 127.0.0.1 5002 > outputs/select_clientA.txt 2>&1 &
printf 'from client B\n' | "$BIN/echo_client.exe" 127.0.0.1 5002 > outputs/select_clientB.txt 2>&1 &
sleep 3; kill $SS 2>/dev/null

echo "==> 6. Threaded echo (port 5003)"
"$BIN/thread_server.exe" 5003 > outputs/thread_server.txt 2>&1 &
TS=$!; sleep 1
printf 'client one\n' | "$BIN/echo_client.exe" 127.0.0.1 5003 > /dev/null 2>&1 &
printf 'client two\n' | "$BIN/echo_client.exe" 127.0.0.1 5003 > /dev/null 2>&1 &
sleep 3; kill $TS 2>/dev/null

echo "==> 7. Chat system (port 6000)"
"$BIN/chat_server.exe" 6000 > outputs/chat_server.txt 2>&1 &
CS=$!; sleep 1
# Anna connects first and chats
( printf '/nick Anna\n'; sleep 4; printf 'Hello Omar\n'; sleep 4; printf '/who\n'; sleep 4 ) \
  | "$BIN/chat_client.exe" 127.0.0.1 6000 > outputs/chat_anna.txt 2>&1 &
sleep 1
# Omar connects, tries a duplicate name, then quits
( printf '/nick Omar\n'; sleep 6; printf '/nick Anna\n'; sleep 2; printf '/quit\n' ) \
  | "$BIN/chat_client.exe" 127.0.0.1 6000 > outputs/chat_omar.txt 2>&1 &
sleep 13; kill $CS 2>/dev/null

echo "==> 8. BONUS: slow-loris DoS vs single-threaded web server (port 8081)"
"$BIN/web_server.exe" 8081 www > outputs/bonus_server.txt 2>&1 &
BS=$!; sleep 1
# hold 8 half-open connections for ~12s
( sleep 12; echo ) | "$BIN/crash_webserver.exe" 127.0.0.1 8081 8 > outputs/bonus_attacker.txt 2>&1 &
sleep 3
# a normal request now stalls: measure how long it takes (curl's own timer)
{ echo '### normal request while server is under attack:'; \
  curl.exe -s -o /dev/null -w 'http_code=%{http_code} total_time=%{time_total}s\n' --max-time 20 http://localhost:8081/ ; } \
  > outputs/bonus_normal_request.txt 2>&1
sleep 12; kill $BS 2>/dev/null

wait 2>/dev/null
echo "ALL_DONE"
