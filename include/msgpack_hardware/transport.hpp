//
// transport.hpp
//
// @author Natesh Narain <nnaraindev@gmail.com>
// @date Dec 06 2026
//

#ifndef MSGPACK_HARDWARE__TRANSPORT_HPP_
#define MSGPACK_HARDWARE__TRANSPORT_HPP_

#include <string>

namespace msgpack_hardware
{

/**
 * @brief Transport class for MessagePack RPC communication.
 *
 * This class provides an abstraction for communication over Unix sockets or serial ports.
 * Based on: https://docs.arduino.cc/tutorials/uno-q/routerbridge-multilanguage/
 */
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
