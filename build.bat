@echo off
REM build.bat - compile every program with g++ (MinGW-w64) into the bin folder.
REM Needs a MODERN g++ (9 or later, posix thread model) for <filesystem> and <thread>.
setlocal
if not exist bin mkdir bin

set FLAGS=-std=c++17 -O2 -Wall -Wextra
set LIBS=-lws2_32

for %%F in (hello daytime_server daytime_client daytime_server2 daytime_client2 ^
            echo_server echo_client web_server frame_server frame_client ^
            thread_server select_server chat_server chat_client crash_webserver) do (
  echo Building %%F ...
  g++ %FLAGS% -o bin\%%F.exe %%F.cpp %LIBS%
)
echo Done. Binaries are in the bin folder.
endlocal
