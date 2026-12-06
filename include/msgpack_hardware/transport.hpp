#ifndef MSGPACK_HARDWARE__TRANSPORT_HPP_
#define MSGPACK_HARDWARE__TRANSPORT_HPP_

#include <string>

namespace msgpack_hardware
{

class Transport
{
public:
  Transport() = default;
  ~Transport();
  Transport(const Transport &) = delete;
  Transport & operator=(const Transport &) = delete;

  bool open(const std::string & type, const std::string & path, std::string & error);
  bool notify(const std::string & method, bool value, std::string & error);
  void close();

private:
  int fd_ = -1;
  bool socket_ = false;
};

}  // namespace msgpack_hardware

#endif  // MSGPACK_HARDWARE__TRANSPORT_HPP_
