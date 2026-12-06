# MessagePack hardware interface

Generic MessagePack ros2_control hardware component for interfacing with [Arduino Router](https://docs.arduino.cc/tutorials/uno-q/routerbridge-multilanguage/).

## Build

```bash
rosdep install --from-paths src/msgpack_hardware --ignore-src -r -y
colcon build --packages-select msgpack_hardware
source install/setup.bash
```

## Router LED example

On the UNO Q, compile and upload `arduino/router_led` with the
`Arduino_RouterBridge` library installed and ensure `arduino-router` is running.
The sketch registers `set_led_state` with the router; the built-in LED is
active-low. Make sure the Linux user can access `/var/run/arduino-router.sock`.


On the arduino:

```bash
arduino@unoq: arduino-cli upload --fqbn arduino:zephyr:unoq --port /dev/ttyHS1 .
```

Start the controller:

```bash
user@ubuntu: ros2 launch msgpack_hardware led.launch.py
```

In another sourced shell, alternate these commands to blink the LED:

```bash
ros2 topic pub --once /led_controller/commands std_msgs/msg/Float64MultiArray '{data: [1.0]}'
ros2 topic pub --once /led_controller/commands std_msgs/msg/Float64MultiArray '{data: [0.0]}'
```
