#pragma once

#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/time/real_time_clock.h"
#include <map>
#include <vector>

namespace esphome {
namespace fdx_reader {

class FDXReader : public Component, public uart::UARTDevice {
 public:
  FDXReader(uart::UARTComponent *parent) : uart::UARTDevice(parent) {}

  void setup() override;
  void loop() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  // Setters for sensors
  void set_last_tag_sensor(text_sensor::TextSensor *sensor) { last_tag_sensor_ = sensor; }
  void set_last_scan_time_sensor(text_sensor::TextSensor *sensor) { last_scan_time_sensor_ = sensor; }
  void set_known_tags_sensor(text_sensor::TextSensor *sensor) { known_tags_sensor_ = sensor; }
  void set_tag_detected_sensor(binary_sensor::BinarySensor *sensor) { tag_detected_sensor_ = sensor; }
  void set_total_scans_sensor(sensor::Sensor *sensor) { total_scans_sensor_ = sensor; }
  void set_time(time::RealTimeClock *time) { time_ = time; }

 protected:
  void process_packet();

  // Buffer for receiving data
  std::vector<uint8_t> buffer_;
  bool receiving_{false};

  // Tag tracking
  std::map<std::string, std::string> known_tags_;
  int scan_count_{0};

  // Sensors
  text_sensor::TextSensor *last_tag_sensor_{nullptr};
  text_sensor::TextSensor *last_scan_time_sensor_{nullptr};
  text_sensor::TextSensor *known_tags_sensor_{nullptr};
  binary_sensor::BinarySensor *tag_detected_sensor_{nullptr};
  sensor::Sensor *total_scans_sensor_{nullptr};
  time::RealTimeClock *time_{nullptr};

  static const int MAX_PACKET_SIZE = 64;
};

}  // namespace fdx_reader
}  // namespace esphome
