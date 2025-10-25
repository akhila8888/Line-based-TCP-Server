#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <cmath>
#include <cerrno>
#include <csignal>
#include <vector>
#include <memory>

#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <sys/select.h>
#include <calcLib.h>

#define MAX_BUFFER 1024
#define TIMEOUT_SEC 5
#define BACKLOG 5

// Helper: read a line with timeout
int read_line(int sockfd, std::string &out, int timeout_sec)
{
  fd_set readfds;
  struct timeval tv{};
  tv.tv_sec = timeout_sec;
  tv.tv_usec = 0;
  out.clear();

  char ch;
  while (true)
  {
    FD_ZERO(&readfds);
    FD_SET(sockfd, &readfds);

    int result = select(sockfd + 1, &readfds, nullptr, nullptr, &tv);
    if (result < 0)
    {
      if (errno == EINTR)
        continue;
      return -1; // Error
    }
    else if (result == 0)
    {
      return 0; // Timeout
    }

    int bytes = recv(sockfd, &ch, 1, 0);
    if (bytes <= 0)
      return -1; // Closed or error

    out.push_back(ch);
    if (ch == '\n')
      return out.size();
  }
}

bool parse_host_port(const std::string &input, std::string &host, std::string &port)
{
  if (input.empty())
    return false;

  if (input[0] == '[')
  {
    size_t pos = input.find("]:");
    if (pos == std::string::npos)
      return false;
    host = input.substr(1, pos - 1);
    port = input.substr(pos + 2);
  }
  else
  {
    size_t pos = input.rfind(':');
    if (pos == std::string::npos)
      return false;
    host = input.substr(0, pos);
    port = input.substr(pos + 1);
  }
  return !host.empty() && !port.empty();
}

int main(int argc, char *argv[])
{
  if (argc != 2)
  {
    std::cout << "Usage: " << argv[0] << " <IP|DNS>:<PORT>" << std::endl;
    return 1;
  }

  std::string bind_host, port_str;
  if (!parse_host_port(argv[1], bind_host, port_str))
  {
    std::cout << "Invalid input format. Use <IP|DNS>:<PORT>\n";
    return 1;
  }

  initCalcLib();

  struct addrinfo hints{}, *res;
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = AI_PASSIVE;

  int status = getaddrinfo(bind_host.empty() ? nullptr : bind_host.c_str(),
                           port_str.c_str(), &hints, &res);
  if (status != 0)
  {
    std::cout << "ERROR: RESOLVE BIND ADDRESS ISSUE: " << gai_strerror(status) << std::endl;
    return 1;
  }

  int sockfd = -1;
  for (auto *p = res; p != nullptr; p = p->ai_next)
  {
    sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
    if (sockfd < 0)
      continue;

    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (bind(sockfd, p->ai_addr, p->ai_addrlen) == 0)
    {
      if (listen(sockfd, BACKLOG) == 0)
        break;
    }
    close(sockfd);
    sockfd = -1;
  }
  freeaddrinfo(res);

  if (sockfd < 0)
  {
    std::cerr << "ERROR: FAILED TO BIND TO ANY ADDRESS\n";
    return 1;
  }

  std::cout << "Server listening on " << bind_host << ":" << port_str << std::endl;

  while (true)
  {
    struct sockaddr_storage client_addr{};
    socklen_t client_len = sizeof(client_addr);
    int client_sock = accept(sockfd, (struct sockaddr *)&client_addr, &client_len);
    if (client_sock < 0)
    {
      perror("accept");
      continue;
    }

    const char *protocol = "TEXT TCP 1.0\n\n";
    send(client_sock, protocol, strlen(protocol), 0);

    std::string line;
    int bytes = read_line(client_sock, line, TIMEOUT_SEC);
    if (bytes <= 0 || line != "OK\n")
    {
      close(client_sock);
      continue;
    }

    std::string op = randomType();
    std::string msg;
    double fv1 = 0, fv2 = 0, fresult = 0;
    int iv1 = 0, iv2 = 0, iresult = 0;
    bool is_float = (op[0] == 'f');

    if (is_float)
    {
      fv1 = randomFloat();
      fv2 = randomFloat();
      msg = op + " " + std::to_string(fv1) + " " + std::to_string(fv2) + "\n";

      if (op == "fadd")
        fresult = floatAdd(fv1, fv2);
      else if (op == "fsub")
        fresult = floatSub(fv1, fv2);
      else if (op == "fmul")
        fresult = floatMul(fv1, fv2);
      else if (op == "fdiv")
        fresult = floatDiv(fv1, fv2);
    }
    else
    {
      iv1 = randomInt();
      iv2 = randomInt();
      msg = op + " " + std::to_string(iv1) + " " + std::to_string(iv2) + "\n";

      if (op == "add")
        iresult = add(iv1, iv2);
      else if (op == "sub")
        iresult = sub(iv1, iv2);
      else if (op == "mul")
        iresult = mul(iv1, iv2);
      else if (op == "div")
        iresult = intDiv(iv1, iv2);
    }

    send(client_sock, msg.c_str(), msg.size(), 0);

    line.clear();
    bytes = read_line(client_sock, line, TIMEOUT_SEC);
    if (bytes <= 0)
    {
      const char *timeout_msg = "ERROR TO\n";
      send(client_sock, timeout_msg, strlen(timeout_msg), 0);
      close(client_sock);
      continue;
    }

    bool match = false;
    if (is_float)
    {
      double client_val;
      if (sscanf(line.c_str(), "%lf", &client_val) == 1)
        match = std::fabs(fresult - client_val) < 0.0001;
    }
    else
    {
      int client_val;
      if (sscanf(line.c_str(), "%d", &client_val) == 1)
        match = (client_val == iresult);
    }

    std::string response = match ? "OK\n" : "ERROR\n";
    send(client_sock, response.c_str(), response.size(), 0);
    close(client_sock);
  }

  close(sockfd);
  return 0;
}
