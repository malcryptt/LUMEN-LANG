#include "../vm/vm.h"
#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <netdb.h>
#include <regex>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

namespace lumen {
namespace stdlib {

Value http_get(int arg_count, Value *args) {
  if (arg_count < 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    return NilValue();
  }
  std::string url = as_string(args[0])->chars;

  // Basic URL parsing: http://host:port/path
  std::regex url_regex("http://([^:/]+)(:([0-9]+))?(/.*)?");
  std::smatch match;
  if (!std::regex_match(url, match, url_regex)) {
    return NilValue();
  }

  std::string host = match[1];
  std::string port_str = match[3].matched ? match[3].str() : "80";
  std::string path = match[4].matched ? match[4].str() : "/";

  struct hostent *server = gethostbyname(host.c_str());
  if (!server)
    return NilValue();

  int sock = socket(AF_INET, SOCK_STREAM, 0);
  if (sock < 0)
    return NilValue();

  struct sockaddr_in serv_addr;
  serv_addr.sin_family = AF_INET;
  serv_addr.sin_port = htons(std::stoi(port_str));
  memcpy(&serv_addr.sin_addr.s_addr, server->h_addr, server->h_length);

  if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
    close(sock);
    return NilValue();
  }

  std::string request = "GET " + path + " HTTP/1.1\r\nHost: " + host +
                        "\r\nConnection: close\r\n\r\n";
  send(sock, request.c_str(), request.length(), 0);

  std::string response;
  char buffer[4096];
  int bytes;
  while ((bytes = recv(sock, buffer, sizeof(buffer), 0)) > 0) {
    response.append(buffer, bytes);
  }
  close(sock);

  // Extract body (after \r\n\r\n)
  size_t body_pos = response.find("\r\n\r\n");
  if (body_pos != std::string::npos) {
    return ObjValue(new ObjString(response.substr(body_pos + 4)));
  }

  return ObjValue(new ObjString(response));
}

void register_http_lib(VM &vm) { vm.register_fn("http_get", http_get); }

} // namespace stdlib
} // namespace lumen
