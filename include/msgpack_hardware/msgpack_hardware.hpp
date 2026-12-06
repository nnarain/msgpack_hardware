//
// msgpack_hardware.hpp
//
// @author Natesh Narain <nnaraindev@gmail.com>
// @date Dec 06 2026
//

#ifndef MSGPACK_HARDWARE__MSGPACK_HARDWARE_HPP_
#define MSGPACK_HARDWARE__MSGPACK_HARDWARE_HPP_

#include <string>
#include <vector>

#include "hardware_interface/system_interface.hpp"
#include "msgpack_hardware/transport.hpp"

namespace msgpack_hardware
{
/**
 * @brief MsgPackHardware class for MessagePack RPC communication.
 *
 * This class provides a generic hardware interface using MessagePack RPC for ros2_control.
 */
class MsgPackHardware : public hardware_interface::SystemInterface
{
public:
  hardware_interface::CallbackReturn on_init(
    const hardware_interface::HardwareInfo & info) override;
  std::vector<hardware_interface::CommandInterface> export_command_interfaces() override;
  hardware_interface::CallbackReturn on_activate(const rclcpp_lifecycle::State & state) override;
  hardware_interface::CallbackReturn on_deactivate(const rclcpp_lifecycle::State & state) override;
  hardware_interface::return_type read(const rclcpp::Time &, const rclcpp::Duration &) override;
  hardware_interface::return_type write(const rclcpp::Time &, const rclcpp::Duration &) override;

private:
  Transport transport_;
  std::string transport_type_;
  std::string path_;
  std::string method_;
  double command_ = 0.0;
  bool last_command_ = false;
};

}  // namespace msgpack_hardware

#endif  // MSGPACK_HARDWARE__MSGPACK_HARDWARE_HPP_
