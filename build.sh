#!/usr/bin/env bash
# build.sh - compile every program with g++ into ./bin
# Linux: no extra libs. Windows (MinGW/MSYS2): add -lws2_32 automatically.
set -e
mkdir -p bin

FLAGS="-std=c++17 -O2 -Wall -Wextra -pthread"
LIBS=""
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) LIBS="-lws2_32" ;;
esac

PROGRAMS="hello daytime_server daytime_client daytime_server2 daytime_client2 \
echo_server echo_client web_server frame_server frame_client \
thread_server select_server chat_server chat_client crash_webserver"

for f in $PROGRAMS; do
  echo "Building $f ..."
  g++ $FLAGS -o "bin/$f" "$f.cpp" $LIBS
done
echo "Done. Binaries are in ./bin"
