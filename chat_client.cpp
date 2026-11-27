// chat_client.cpp - ASSIGNMENT (Section 11): chat client.
//
// Two threads so incoming text shows while the user types (R10):
//   - main thread   : reads the keyboard and sends each line
//   - reader thread : receives from the server and prints it
// Portable: net.hpp only, no #ifdef here (R11).
#include <atomic>
#include <iostream>
#include <string>
#include <thread>
#include "net.hpp"

int main(int argc, char** argv) {
  const char* host = (argc > 1) ? argv[1] : "127.0.0.1";
  const char* port = (argc > 2) ? argv[2] : "6000";
  try {
    net::Runtime runtime;
    net::Socket s = net::tcp_connect(host, port);
    socket_t fd = s.get();
    std::atomic<bool> running{true};

    // reader thread: show incoming text while the user types
    std::thread reader([fd, &running]() {
      char buf[2048];
      while (running) {
        long long n = net::recv_some(fd, buf, sizeof buf);
        if (n <= 0) break;
        std::cout.write(buf, static_cast<std::streamsize>(n));
        std::cout.flush();
      }
      running = false;
      std::cout << "\n[disconnected]\n";
    });

    std::string line;
    while (running && std::getline(std::cin, line)) {
      line += "\n";
      if (!net::send_all(fd, line.data(), line.size())) break;
      if (line == "/quit\n") break;
    }

    running = false;
    net::shutdown_send(fd);  // unblock the reader's recv()
    reader.join();
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  }
  return 0;
}
