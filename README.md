# MessagePack hardware interface

An initial ROS 2 control system plugin for a single boolean GPIO, intended for
the Arduino UNO Q. It sends MessagePack-RPC notifications
`[2, "set_led_state", [true or false]]`, serialized with msgpack-cxx, over
either the router's Unix socket or a direct serial connection.

The command interface is a `double` accepting exactly `0.0` (off) or `1.0`
(on). The plugin sends off on activation and deactivation, and sends subsequent
commands only when they change. It exports no state interface: notifications have
no acknowledgement, and a successful write does not prove that the MCU received
or applied a command. An unavailable router method can also be dropped silently.
The plugin reports local connection and write failures to ros2_control. It does
not automatically reconnect or guarantee off after a disconnect or crash. Do not
use this initial interface for safety-critical hardware. Serialization allocates
memory and is not hard-real-time safe.

## Build

Install the ROS 2 control dependencies and MessagePack headers (on Debian/Ubuntu,
`libmsgpack-cxx-dev`; the `msgpack` rosdep key installs `libmsgpack-dev`), then:

```bash
rosdep install --from-paths src/msgpack_hardware --ignore-src -r -y
colcon build --packages-select msgpack_hardware
source install/setup.bash
```

## Router LED example

On the UNO Q, compile and upload `examples/router_led` with the
`Arduino_RouterBridge` library installed and ensure `arduino-router` is running.
The sketch registers `set_led_state` with the router; the built-in LED is
active-low. Make sure the Linux user can access `/var/run/arduino-router.sock`.
Start the controller:

```bash
ros2 launch msgpack_hardware led.launch.py
```

In another sourced shell, alternate these commands to blink the LED:

```bash
ros2 topic pub --once /led_controller/commands std_msgs/msg/Float64MultiArray '{data: [1.0]}'
ros2 topic pub --once /led_controller/commands std_msgs/msg/Float64MultiArray '{data: [0.0]}'
```

## Direct serial

Stop `arduino-router` before using `/dev/ttyHS1`; the serial device must have
only one reader. Upload `examples/serial_led` with `Arduino_RPClite` installed.
Change the hardware parameters in `examples/led.urdf` to `transport=serial` and
`path=/dev/ttyHS1`, rebuild and source the workspace, then launch as above.
The serial link is fixed at 115200 baud, 8N1, without flow control. Restore the
router service and router sketch when switching back. Uploading may also require
exclusive access to the serial port.

## Configuration

The example URDF defines one GPIO with one double command interface, no joints,
and no state interfaces. Hardware parameters `transport` (`unix` or `serial`),
`path`, and `rpc_method` are required. The MCU must expose the same method and
accept one MessagePack boolean. This is intentionally a small LED-oriented
starting point, not yet a general joint, sensor, or request/response interface.

References: the vault notes **UNO Q Transport Protocol** and **ROS 2 Control -
MessagePack Hardware Interface**, and [Arduino's router RPC tutorial](https://docs.arduino.cc/tutorials/uno-q/routerbridge-multilanguage/).