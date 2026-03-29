#include "../vm/vm.h"
#include <arpa/inet.h>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace lumen {
namespace stdlib {

class RedisClient {
  int sock;

public:
  RedisClient() : sock(-1) {}
  ~RedisClient() {
    if (sock != -1)
      close(sock);
  }

  bool connect_to(const std::string &host, int port) {
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
      return false;
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, host.c_str(), &server_addr.sin_addr);

    return connect(sock, (struct sockaddr *)&server_addr,
                   sizeof(server_addr)) == 0;
  }

  bool set(const std::string &key, const std::string &val) {
    if (sock == -1)
      return false;
    std::string cmd = "*3\r\n$3\r\nSET\r\n$" + std::to_string(key.length()) +
                      "\r\n" + key + "\r\n$" + std::to_string(val.length()) +
                      "\r\n" + val + "\r\n";
    send(sock, cmd.c_str(), cmd.length(), 0);
    char buf[1024];
    recv(sock, buf, sizeof(buf), 0);
    return std::string(buf).find("+OK") != std::string::npos;
  }

  std::string get(const std::string &key) {
    if (sock == -1)
      return "";
    std::string cmd = "*2\r\n$3\r\nGET\r\n$" + std::to_string(key.length()) +
                      "\r\n" + key + "\r\n";
    send(sock, cmd.c_str(), cmd.length(), 0);
    char buf[4096];
    int n = recv(sock, buf, sizeof(buf), 0);
    if (n <= 0)
      return "";
    // Primitive RESP parser for bulk strings
    std::string res(buf, n);
    if (res[0] == '$') {
      size_t start = res.find("\r\n") + 2;
      size_t end = res.find("\r\n", start);
      return res.substr(start, end - start);
    }
    return "";
  }
};

static RedisClient global_redis;

Value pixel_redis_conn(int arg_count, Value *args) {
  if (arg_count < 2)
    return BoolValue(false);
  return BoolValue(global_redis.connect_to(as_string(args[0])->chars,
                                           (int)args[1].as_number()));
}

Value pixel_redis_set(int arg_count, Value *args) {
  if (arg_count < 2)
    return BoolValue(false);
  return BoolValue(
      global_redis.set(as_string(args[0])->chars, as_string(args[1])->chars));
}

Value pixel_redis_get(int arg_count, Value *args) {
  if (arg_count < 1)
    return NilValue();
  std::string val = global_redis.get(as_string(args[0])->chars);
  return ObjValue(new ObjString(val));
}

void register_pixel_redis(VM &vm) {
  vm.register_fn("redis_conn", pixel_redis_conn);
  vm.register_fn("redis_set", pixel_redis_set);
  vm.register_fn("redis_get", pixel_redis_get);
}

} // namespace stdlib
} // namespace lumen
