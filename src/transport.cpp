//
// transport.cpp
//
// @author Natesh Narain <nnaraindev@gmail.com>
// @date Dec 06 2026
//

#include "msgpack_hardware/transport.hpp"

#include <fcntl.h>
#include <msgpack.hpp>
#include <sys/socket.h>
#include <sys/un.h>
#include <termios.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>

namespace msgpack_hardware
{

Transport::~Transport()
{
  close();
}

bool Transport::open(const std::string & type, const std::string & path, std::string & error)
{
  close();
  if (type == "unix") {
    sockaddr_un address{};
    address.sun_family = AF_UNIX;
    if (path.empty() || path.size() >= sizeof(address.sun_path)) {
      error = "Invalid Unix socket path";
      return false;
    }
    std::memcpy(address.sun_path, path.c_str(), path.size() + 1);
    fd_ = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd_ >= 0 && ::connect(fd_, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == 0) {
      socket_ = true;
      const int flags = fcntl(fd_, F_GETFL);
      if (flags >= 0 && fcntl(fd_, F_SETFL, flags | O_NONBLOCK) == 0) {
        return true;
      }
    }
  } else if (type == "serial") {
    fd_ = ::open(path.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (fd_ >= 0) {
      termios settings{};
      if (tcgetattr(fd_, &settings) == 0) {
        cfmakeraw(&settings);
        settings.c_cflag &= ~(PARENB | CSTOPB | CSIZE | CRTSCTS);
        settings.c_cflag |= CS8 | CLOCAL | CREAD;
        if (cfsetispeed(&settings, B115200) == 0 &&
          cfsetospeed(&settings, B115200) == 0 && tcsetattr(fd_, TCSANOW, &settings) == 0)
        {
          return true;
        }
      }
    }
  } else {
    error = "Transport type must be 'unix' or 'serial'";
    return false;
  }
  error = std::strerror(errno);
  close();
  return false;
}

bool Transport::notify(const std::string & method, bool value, std::string & error)
{
  if (fd_ < 0) {
    error = "Transport is not open";
    return false;
  }

  msgpack::sbuffer buffer;
  msgpack::packer<msgpack::sbuffer> packer(buffer);
  packer.pack_array(3);
  packer.pack(2);
  packer.pack(method);
  packer.pack_array(1);
  packer.pack(value);

  ssize_t written;
  do {
    written = socket_ ? ::send(fd_, buffer.data(), buffer.size(), MSG_NOSIGNAL) :
      ::write(fd_, buffer.data(), buffer.size());
  } while (written < 0 && errno == EINTR);
  if (written < 0 || static_cast<size_t>(written) != buffer.size()) {
    error = written < 0 ? std::strerror(errno) : "Partial MessagePack frame written";
    close();
    return false;
  }
  return true;
}

void Transport::close()
{
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
  socket_ = false;
}

}  // namespace msgpack_hardware
