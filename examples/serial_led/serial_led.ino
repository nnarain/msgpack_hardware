#include <Arduino_RPClite.h>

SerialTransport transport(Serial1);
RPCServer server(transport);

void set_led_state(bool state)
{
  digitalWrite(LED_BUILTIN, state ? LOW : HIGH);
}

void setup()
{
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  Serial1.begin(115200);
  server.bind("set_led_state", set_led_state);
}

void loop()
{
  server.run();
}