//
// msgpack_hardware.cpp
//
// @author Natesh Narain <nnaraindev@gmail.com>
// @date Dec 06 2026
//

#include "msgpack_hardware/msgpack_hardware.hpp"

#include <string>

#include "pluginlib/class_list_macros.hpp"
#include "rclcpp/rclcpp.hpp"

namespace msgpack_hardware
{

hardware_interface::CallbackReturn MsgPackHardware::on_init(
  const hardware_interface::HardwareInfo & info)
{
  if (hardware_interface::SystemInterface::on_init(info) !=
    hardware_interface::CallbackReturn::SUCCESS)
  {
    return hardware_interface::CallbackReturn::ERROR;
  }
  if (!info.joints.empty() || !info.sensors.empty() || info.gpios.size() != 1 ||
    info.gpios[0].command_interfaces.size() != 1 || !info.gpios[0].state_interfaces.empty() ||
    info.gpios[0].command_interfaces[0].data_type != "double")
  {
    RCLCPP_ERROR(rclcpp::get_logger("msgpack_hardware"),
      "Expected one GPIO with one double command interface and no state interfaces");
    return hardware_interface::CallbackReturn::ERROR;
  }
  const auto & params = info.hardware_parameters;
  const auto type = params.find("transport");
  const auto path = params.find("path");
  const auto method = params.find("rpc_method");
  if (type == params.end() || (type->second != "unix" && type->second != "serial") ||
    path == params.end() || path->second.empty() || method == params.end() ||
    method->second.empty())
  {
    RCLCPP_ERROR(rclcpp::get_logger("msgpack_hardware"),
      "Set transport (unix or serial), path, and rpc_method hardware parameters");
    return hardware_interface::CallbackReturn::ERROR;
  }
  transport_type_ = type->second;
  path_ = path->second;
  method_ = method->second;
  return hardware_interface::CallbackReturn::SUCCESS;
}

std::vector<hardware_interface::CommandInterface> MsgPackHardware::export_command_interfaces()
{
  std::vector<hardware_interface::CommandInterface> interfaces;
  interfaces.emplace_back(info_.gpios[0].name, info_.gpios[0].command_interfaces[0].name,
      &command_);
  return interfaces;
}

hardware_interface::CallbackReturn MsgPackHardware::on_activate(const rclcpp_lifecycle::State &)
{
  std::string error;
  if (!transport_.open(transport_type_, path_, error) || !transport_.notify(method_, false,
      error))
  {
    RCLCPP_ERROR(rclcpp::get_logger("msgpack_hardware"), "Activation failed: %s", error.c_str());
    transport_.close();
    return hardware_interface::CallbackReturn::ERROR;
  }
  command_ = 0.0;
  last_command_ = false;
  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::CallbackReturn MsgPackHardware::on_deactivate(const rclcpp_lifecycle::State &)
{
  std::string error;
  const bool sent = transport_.notify(method_, false, error);
  transport_.close();
  command_ = 0.0;
  last_command_ = false;
  if (!sent) {
    RCLCPP_ERROR(rclcpp::get_logger("msgpack_hardware"), "Deactivation failed: %s", error.c_str());
    return hardware_interface::CallbackReturn::ERROR;
  }
  return hardware_interface::CallbackReturn::SUCCESS;
}

hardware_interface::return_type MsgPackHardware::read(
  const rclcpp::Time &,
  const rclcpp::Duration &)
{
  return hardware_interface::return_type::OK;
}

hardware_interface::return_type MsgPackHardware::write(
  const rclcpp::Time &,
  const rclcpp::Duration &)
{
  if (command_ != 0.0 && command_ != 1.0) {
    RCLCPP_ERROR(rclcpp::get_logger("msgpack_hardware"), "GPIO command must be 0 or 1");
    return hardware_interface::return_type::ERROR;
  }
  const bool value = command_ == 1.0;
  if (value != last_command_) {
    std::string error;
    if (!transport_.notify(method_, value, error)) {
      RCLCPP_ERROR(rclcpp::get_logger("msgpack_hardware"), "Write failed: %s", error.c_str());
      return hardware_interface::return_type::ERROR;
    }
    last_command_ = value;
  }
  return hardware_interface::return_type::OK;
}

}  // namespace msgpack_hardware

PLUGINLIB_EXPORT_CLASS(msgpack_hardware::MsgPackHardware, hardware_interface::SystemInterface)
