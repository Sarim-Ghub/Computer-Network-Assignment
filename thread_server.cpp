// thread_server.cpp - Tutorial 8: echo server, one std::thread per client.
// (The manual's printed listing accidentally repeated frame_server; this is the
//  correct threaded echo server described in Section 10.1.)
#include <atomic>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include "net.hpp"

static std::atomic<int> g_active{0};        // shared counter
static std::mutex       g_log;              // protects std::cout

static void serve(net::Socket client, std::string who) {
  {
    std::lock_guard<std::mutex> lk(g_log);
    std::cout << who << " connected. Active clients: " << ++g_active << "\n";
  }
  char buf[1024];
  for (;;) {
    long long n = net::recv_some(client.get(), buf, sizeof buf);
    if (n <= 0) break;                       // closed or error
    if (!net::send_all(client.get(), buf, static_cast<size_t>(n))) break;
  }
  {
    std::lock_guard<std::mutex> lk(g_log);
    std::cout << who << " disconnected. Active clients: " << --g_active << "\n";
  }
} // the Socket destructor closes this client's socket

int main(int argc, char** argv) {
  const char* port = (argc > 1) ? argv[1] : "5000";
  try {
    net::Runtime runtime;
    net::Socket listener = net::tcp_listen(port);
    std::cout << "Threaded echo server on port " << port << "\n";
    for (;;) {
      sockaddr_storage peer{};
      sock_len peer_len = sizeof peer;
      net::Socket client(accept(listener.get(),
                         reinterpret_cast<sockaddr*>(&peer), &peer_len));
      if (!client.valid()) continue;
      std::string who = net::peer_name(reinterpret_cast<sockaddr*>(&peer), peer_len);
      // one thread for each client; it frees itself when the client leaves
      std::thread(serve, std::move(client), who).detach();
    }
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  }
}
