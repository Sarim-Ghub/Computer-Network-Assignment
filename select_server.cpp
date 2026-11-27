// select_server.cpp - Tutorial 9: one thread serves many clients with select().
// Echo server: no threads, no locks. (Base design that the chat server extends.)
#include <algorithm>
#include <iostream>
#include <vector>
#include "net.hpp"

int main(int argc, char** argv) {
  const char* port = (argc > 1) ? argv[1] : "5000";
  try {
    net::Runtime runtime;
    net::Socket listener = net::tcp_listen(port);
    socket_t lfd = listener.get();
    std::vector<socket_t> clients;
    std::cout << "select() echo server on port " << port << "\n";

    for (;;) {
      fd_set rset;
      FD_ZERO(&rset);
      FD_SET(lfd, &rset);
      socket_t maxfd = lfd;
      for (socket_t c : clients) {
        FD_SET(c, &rset);
        if (c > maxfd) maxfd = c;
      }

      int ready = select(static_cast<int>(maxfd) + 1, &rset, nullptr, nullptr, nullptr);
      if (ready < 0) break;

      // new connection
      if (FD_ISSET(lfd, &rset)) {
        socket_t cs = accept(lfd, nullptr, nullptr);
        if (cs != INVALID_SOCK) {
          clients.push_back(cs);
          std::cout << "Client added. Total: " << clients.size() << "\n";
        }
      }

      // data from existing clients
      std::vector<socket_t> dropped;
      for (socket_t c : clients) {
        if (!FD_ISSET(c, &rset)) continue;
        char buf[1024];
        long long n = net::recv_some(c, buf, sizeof buf);
        if (n <= 0) dropped.push_back(c);
        else net::send_all(c, buf, static_cast<size_t>(n));
      }
      for (socket_t c : dropped) {
        net::close_socket(c);
        clients.erase(std::remove(clients.begin(), clients.end(), c), clients.end());
        std::cout << "Client removed. Total: " << clients.size() << "\n";
      }
    }
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  }
}
