#include <fcntl.h>
#include <poll.h>
#include <pty.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <termios.h>
#include <unistd.h>

#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include <ament_index_cpp/get_package_share_directory.hpp>
#include <gtest/gtest.h>
#include <hardware_interface/resource_manager.hpp>
#include <msgpack.hpp>
#include <pluginlib/class_loader.hpp>

#include "msgpack_hardware/msgpack_hardware.hpp"
#include "msgpack_hardware/transport.hpp"

namespace
{

class SocketTest : public ::testing::Test
{
protected:
  void SetUp() override
  {
    char name[] = "/tmp/msgpack-hardware-XXXXXX";
    char * directory = mkdtemp(name);
    ASSERT_NE(directory, nullptr);
    directory_ = directory;
    path_ = directory_ + "/router.sock";
    listener_ = socket(AF_UNIX, SOCK_STREAM, 0);
    ASSERT_GE(listener_, 0);
    sockaddr_un address{};
    address.sun_family = AF_UNIX;
    std::strcpy(address.sun_path, path_.c_str());
    ASSERT_EQ(bind(listener_, reinterpret_cast<sockaddr *>(&address), sizeof(address)), 0);
    ASSERT_EQ(listen(listener_, 1), 0);
  }

  void TearDown() override
  {
    if (peer_ >= 0) {close(peer_);}
    if (listener_ >= 0) {close(listener_);}
    unlink(path_.c_str());
    rmdir(directory_.c_str());
  }

  void expect_frame(int fd, bool value)
  {
    pollfd descriptor{fd, POLLIN, 0};
    ASSERT_EQ(poll(&descriptor, 1, 1000), 1);
    char bytes[256];
    const ssize_t count = read(fd, bytes, sizeof(bytes));
    ASSERT_GT(count, 0);
    auto message = msgpack::unpack(bytes, static_cast<size_t>(count));
    const auto & frame = message.get();
    ASSERT_EQ(frame.type, msgpack::type::ARRAY);
    ASSERT_EQ(frame.via.array.size, 3u);
    EXPECT_EQ(frame.via.array.ptr[0].as<int>(), 2);
    EXPECT_EQ(frame.via.array.ptr[1].as<std::string>(), "set_led_state");
    const auto & params = frame.via.array.ptr[2];
    ASSERT_EQ(params.type, msgpack::type::ARRAY);
    ASSERT_EQ(params.via.array.size, 1u);
    EXPECT_EQ(params.via.array.ptr[0].type, msgpack::type::BOOLEAN);
    EXPECT_EQ(params.via.array.ptr[0].as<bool>(), value);
  }

  std::string directory_;
  std::string path_;
  int listener_ = -1;
  int peer_ = -1;
};

hardware_interface::HardwareInfo make_info(const std::string & path)
{
  hardware_interface::HardwareInfo info;
  info.name = "uno";
  info.hardware_parameters = {{"transport", "unix"}, {"path", path},
    {"rpc_method", "set_led_state"}};
  hardware_interface::ComponentInfo gpio;
  gpio.name = "led";
  hardware_interface::InterfaceInfo command;
  command.name = "value";
  gpio.command_interfaces.push_back(command);
  info.gpios.push_back(gpio);
  return info;
}

TEST_F(SocketTest, HardwareLifecycleAndCommands)
{
  msgpack_hardware::MsgPackHardware hardware;
  ASSERT_EQ(hardware.on_init(make_info(path_)), hardware_interface::CallbackReturn::SUCCESS);
  auto commands = hardware.export_command_interfaces();
  ASSERT_EQ(commands.size(), 1u);
  ASSERT_EQ(hardware.on_activate(rclcpp_lifecycle::State()),
      hardware_interface::CallbackReturn::SUCCESS);
  peer_ = accept(listener_, nullptr, nullptr);
  ASSERT_GE(peer_, 0);
  expect_frame(peer_, false);

  const rclcpp::Time time(0);
  const auto period = rclcpp::Duration::from_seconds(0.01);
  ASSERT_TRUE(commands[0].set_value(1.0));
  ASSERT_EQ(hardware.write(time, period), hardware_interface::return_type::OK);
  expect_frame(peer_, true);
  ASSERT_EQ(hardware.write(time, period), hardware_interface::return_type::OK);
  pollfd descriptor{peer_, POLLIN, 0};
  EXPECT_EQ(poll(&descriptor, 1, 0), 0);
  ASSERT_TRUE(commands[0].set_value(0.5));
  EXPECT_EQ(hardware.write(time, period), hardware_interface::return_type::ERROR);
  EXPECT_EQ(hardware.on_deactivate(rclcpp_lifecycle::State()),
      hardware_interface::CallbackReturn::SUCCESS);
  expect_frame(peer_, false);
}

TEST_F(SocketTest, RejectsInvalidConfigurationAndMissingSocket)
{
  msgpack_hardware::MsgPackHardware hardware;
  auto info = make_info(path_);
  info.hardware_parameters.erase("rpc_method");
  EXPECT_EQ(hardware.on_init(info), hardware_interface::CallbackReturn::ERROR);
  info = make_info(path_ + ".missing");
  ASSERT_EQ(hardware.on_init(info), hardware_interface::CallbackReturn::SUCCESS);
  EXPECT_EQ(hardware.on_activate(rclcpp_lifecycle::State()),
      hardware_interface::CallbackReturn::ERROR);
}

TEST_F(SocketTest, DisconnectedPeerDoesNotRaiseSigpipe)
{
  msgpack_hardware::Transport transport;
  std::string error;
  ASSERT_TRUE(transport.open("unix", path_, error)) << error;
  peer_ = accept(listener_, nullptr, nullptr);
  ASSERT_GE(peer_, 0);
  close(peer_);
  peer_ = -1;
  EXPECT_FALSE(transport.notify("set_led_state", true, error));
  EXPECT_FALSE(transport.notify("set_led_state", false, error));
}

TEST_F(SocketTest, SerialUsesRaw115200AndMessagePack)
{
  int master = -1;
  int slave = -1;
  char path[128];
  ASSERT_EQ(openpty(&master, &slave, path, nullptr, nullptr), 0);
  msgpack_hardware::Transport transport;
  std::string error;
  ASSERT_TRUE(transport.open("serial", path, error)) << error;
  termios settings{};
  ASSERT_EQ(tcgetattr(slave, &settings), 0);
  EXPECT_EQ(cfgetospeed(&settings), B115200);
  EXPECT_EQ(settings.c_cflag & (PARENB | CSTOPB | CSIZE), CS8);
  EXPECT_EQ(settings.c_lflag & (ICANON | ECHO), 0u);
  ASSERT_TRUE(transport.notify("set_led_state", true, error)) << error;
  expect_frame(master, true);
  close(master);
  close(slave);
}

TEST_F(SocketTest, ResourceManagerLoadsExampleUrdf)
{
  const auto example = ament_index_cpp::get_package_share_directory("msgpack_hardware") +
    "/examples/led.urdf";
  std::ifstream stream(example);
  ASSERT_TRUE(stream.is_open());
  std::string urdf{std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
  const std::string default_path = "/var/run/arduino-router.sock";
  const auto position = urdf.find(default_path);
  ASSERT_NE(position, std::string::npos);
  urdf.replace(position, default_path.size(), path_);

  hardware_interface::ResourceManager manager(
    urdf, std::make_shared<rclcpp::Clock>(), rclcpp::get_logger("resource_test"), true);
  ASSERT_TRUE(manager.command_interface_is_available("led/value"));
  peer_ = accept(listener_, nullptr, nullptr);
  ASSERT_GE(peer_, 0);
  expect_frame(peer_, false);
  auto command = manager.claim_command_interface("led/value");
  ASSERT_TRUE(command.set_value(1.0));
  manager.write(rclcpp::Time(0), rclcpp::Duration::from_seconds(0.01));
  expect_frame(peer_, true);
}

TEST(Plugin, LoadsThroughPluginlib)
{
  pluginlib::ClassLoader<hardware_interface::SystemInterface> loader(
    "hardware_interface", "hardware_interface::SystemInterface");
  EXPECT_NO_THROW(loader.createSharedInstance("msgpack_hardware/MsgPackHardware"));
}

}  // namespace
