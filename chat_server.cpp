// chat_server.cpp - ASSIGNMENT (Section 11): multi-user chat server.
//
// One thread + select() (R2). Up to 60 clients at once (R1). Portable: uses
// net.hpp only, no #ifdef in this file (R11).
//
// Requirements covered:
//   R1  up to 60 clients          R7  /quit closes the connection
//   R2  single thread + select()  R8  join / leave / rename announced to all
//   R3  default name userN        R9  partial + merged lines handled (inbuf)
//   R4  text -> everyone, prefixed R10 (client side)
//   R5  /nick NAME (1-16 w chars, unique)
//   R6  /who lists the users
#include <cctype>
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include "net.hpp"

constexpr int    MAX_CLIENTS = 60;    // R1
constexpr size_t MAX_LINE    = 1024;  // protocol line limit

struct Client {
  std::string name;
  std::string inbuf;   // bytes not yet forming a complete line (R9)
};

// R5: a nickname is 1..16 letters, digits or underscore.
static bool valid_nick(const std::string& n) {
  if (n.empty() || n.size() > 16) return false;
  for (char c : n)
    if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') return false;
  return true;
}

int main(int argc, char** argv) {
  const char* port = (argc > 1) ? argv[1] : "6000";
  try {
    net::Runtime runtime;
    net::Socket listener = net::tcp_listen(port, MAX_CLIENTS);
    socket_t lfd = listener.get();

    std::map<socket_t, Client> clients;
    int next_id = 1;

    std::cout << "Chat server on port " << port
              << " (max " << MAX_CLIENTS << " clients). Ctrl+C to stop.\n";

    // send one line (adds the trailing \n) to one socket
    auto send_line = [](socket_t s, const std::string& line) {
      std::string out = line + "\n";
      net::send_all(s, out.data(), out.size());
    };
    // send a line to everyone except 'except' (pass INVALID_SOCK to reach all)
    auto broadcast = [&](const std::string& line, socket_t except) {
      for (auto& kv : clients)
        if (kv.first != except) send_line(kv.first, line);
    };
    auto name_in_use = [&](const std::string& n, socket_t self) {
      for (auto& kv : clients)
        if (kv.first != self && kv.second.name == n) return true;
      return false;
    };

    for (;;) {
      fd_set rset;
      FD_ZERO(&rset);
      FD_SET(lfd, &rset);
      socket_t maxfd = lfd;
      for (auto& kv : clients) {
        FD_SET(kv.first, &rset);
        if (kv.first > maxfd) maxfd = kv.first;
      }

      int ready = select(static_cast<int>(maxfd) + 1, &rset, nullptr, nullptr, nullptr);
      if (ready < 0) break;

      // ---- new connection ----
      if (FD_ISSET(lfd, &rset)) {
        sockaddr_storage peer{};
        sock_len plen = sizeof peer;
        socket_t cs = accept(lfd, reinterpret_cast<sockaddr*>(&peer), &plen);
        if (cs != INVALID_SOCK) {
          if (static_cast<int>(clients.size()) >= MAX_CLIENTS) {
            std::string full = "Server full. Try again later.\n";
            net::send_all(cs, full.data(), full.size());
            net::close_socket(cs);
          } else {
            Client c;
            c.name = "user" + std::to_string(next_id++);          // R3
            send_line(cs, "Welcome, " + c.name +
                          ". Commands: /nick NAME   /who   /quit");
            broadcast(c.name + " joined", cs);                     // R8
            std::cout << c.name << " joined ("
                      << net::peer_name(reinterpret_cast<sockaddr*>(&peer), plen)
                      << ")\n";
            clients.emplace(cs, std::move(c));
          }
        }
      }

      // ---- data from existing clients ----
      std::vector<socket_t> dropped;
      for (auto& kv : clients) {
        socket_t s = kv.first;
        if (!FD_ISSET(s, &rset)) continue;

        char buf[2048];
        long long n = net::recv_some(s, buf, sizeof buf);
        if (n <= 0) { dropped.push_back(s); continue; }

        Client& cl = kv.second;
        cl.inbuf.append(buf, static_cast<size_t>(n));              // R9: keep partial
        if (cl.inbuf.size() > MAX_LINE * 8) cl.inbuf.clear();      // flood guard

        bool quit = false;
        size_t pos;
        // pull out every complete line; keep the remainder for next recv (R9)
        while ((pos = cl.inbuf.find('\n')) != std::string::npos) {
          std::string line = cl.inbuf.substr(0, pos);
          cl.inbuf.erase(0, pos + 1);
          if (!line.empty() && line.back() == '\r') line.pop_back(); // accept \r\n
          if (line.size() > MAX_LINE) line.resize(MAX_LINE);
          if (line.empty()) continue;

          if (line[0] == '/') {
            std::string cmd, arg;
            size_t sp = line.find(' ');
            if (sp == std::string::npos) cmd = line;
            else { cmd = line.substr(0, sp); arg = line.substr(sp + 1); }

            if (cmd == "/quit") { quit = true; break; }              // R7
            else if (cmd == "/who") {                                // R6
              std::string list = "Users:";
              for (auto& k2 : clients) list += " " + k2.second.name;
              send_line(s, list);
            }
            else if (cmd == "/nick") {                               // R5
              if (!valid_nick(arg))
                send_line(s, "Error: name must be 1-16 letters, digits or _");
              else if (name_in_use(arg, s))
                send_line(s, "Error: that name is in use");
              else {
                std::string old = cl.name;
                cl.name = arg;
                send_line(s, "You are now " + arg);
                broadcast(old + " is now " + arg, s);                // R8
                std::cout << old << " is now " << arg << "\n";
              }
            }
            else send_line(s, "Error: unknown command " + cmd);
          } else {
            broadcast(cl.name + ": " + line, s);                     // R4
          }
        }
        if (quit) dropped.push_back(s);
      }

      // ---- remove dropped clients and tell the others ----
      for (socket_t s : dropped) {
        auto it = clients.find(s);
        if (it == clients.end()) continue;
        std::string nm = it->second.name;
        net::close_socket(s);
        clients.erase(it);
        broadcast(nm + " left", INVALID_SOCK);                       // R8
        std::cout << nm << " left\n";
      }
    }
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << "\n";
    return 1;
  }
  return 0;
}
