#include "fdx_reader.h"
#include "esphome/core/log.h"

namespace esphome {
namespace fdx_reader {

static const char *const TAG = "fdxb";

void FDXReader::setup() {
  ESP_LOGI(TAG, "FDX-B Reader initialized on UART");
  ESP_LOGI(TAG, "Waiting for FDX-B tags (STX=0x02, ETX=0x03)...");
}

void FDXReader::loop() {
  static uint32_t last_debug = 0;
  uint32_t now = millis();

  // Debug log every 10 seconds if we're checking
  if (now - last_debug > 10000) {
    if (available()) {
      ESP_LOGD(TAG, "UART data available");
    }
    last_debug = now;
  }

  while (available()) {
    uint8_t byte;
    read_byte(&byte);

    // Log all received bytes for debugging
    ESP_LOGV(TAG, "RX: 0x%02X", byte);

    switch (byte) {
      case 0x02:  // STX - Start of packet
        buffer_.clear();
        receiving_ = true;
        ESP_LOGD(TAG, "STX received, starting packet");
        break;

      case 0x03:  // ETX - End of packet
        if (receiving_ && !buffer_.empty()) {
          ESP_LOGD(TAG, "ETX received, packet complete (%d bytes)", buffer_.size());
          process_packet();
        }
        receiving_ = false;
        buffer_.clear();
        break;

      default:
        if (receiving_ && buffer_.size() < MAX_PACKET_SIZE) {
          buffer_.push_back(byte);
        }
        break;
    }
  }
}

void FDXReader::process_packet() {
  // Log raw packet data
  std::string hex_data;
  for (uint8_t b : buffer_) {
    char hex[4];
    snprintf(hex, sizeof(hex), "%02X ", b);
    hex_data += hex;
  }
  ESP_LOGI(TAG, "Raw packet: %s", hex_data.c_str());

  // Parse FDX-B data (ISO 11784/11785)
  if (buffer_.size() < 6) {
    ESP_LOGW(TAG, "Packet too short: %d bytes", buffer_.size());
    return;
  }

  // Check if data is ASCII hex characters (0-9, A-F)
  bool is_ascii_hex = true;
  for (uint8_t b : buffer_) {
    if (!((b >= '0' && b <= '9') || (b >= 'A' && b <= 'F') ||
          (b >= 'a' && b <= 'f') || b == 0x0D || b == 0x0A)) {
      is_ascii_hex = false;
      break;
    }
  }

  if (!is_ascii_hex) {
    ESP_LOGW(TAG, "Non-ASCII hex data received");
    return;
  }

  // ASCII hex format from reader
  // Format: [header][country][national_id] in hex ASCII
  // Example: 00BF08262C8F60 = 00(header) BF(191=Croatia) 08262C8F60(ID)

  std::string hex_string;
  for (uint8_t b : buffer_) {
    if (b != 0x0D && b != 0x0A) {  // Skip CR/LF
      hex_string += (char)b;
    }
  }

  if (hex_string.length() < 6) {
    ESP_LOGW(TAG, "Hex string too short: %d chars", hex_string.length());
    return;
  }

  // Extract country code (byte 1, positions 2-3 in hex string)
  uint16_t country_code = std::stoi(hex_string.substr(2, 2), nullptr, 16);

  // Extract national ID (remaining hex digits)
  std::string id_hex = hex_string.substr(4);
  uint64_t national_id = std::stoull(id_hex, nullptr, 16);

  // Format as: Country-NationalID
  char tag_str[64];
  snprintf(tag_str, sizeof(tag_str), "%03d-%012llu",
           country_code, (unsigned long long)national_id);

  std::string tag_id(tag_str);

  // Update last tag sensor
  if (last_tag_sensor_ != nullptr) {
    last_tag_sensor_->publish_state(tag_id);
  }

  // Update tag detected binary sensor
  if (tag_detected_sensor_ != nullptr) {
    tag_detected_sensor_->publish_state(true);
  }

  // Increment scan counter
  scan_count_++;
  if (total_scans_sensor_ != nullptr) {
    total_scans_sensor_->publish_state(scan_count_);
  }

  // Get current timestamp from Home Assistant
  if (time_ != nullptr) {
    auto time = time_->now();
    if (time.is_valid()) {
      char time_str[32];
      snprintf(time_str, sizeof(time_str), "%04d-%02d-%02d %02d:%02d:%02d",
               time.year, time.month, time.day_of_month,
               time.hour, time.minute, time.second);

      if (last_scan_time_sensor_ != nullptr) {
        last_scan_time_sensor_->publish_state(time_str);
      }

      // Store this tag with timestamp
      known_tags_[tag_id] = time_str;

      // Update known tags list
      std::string tags_list;
      for (auto const& pair : known_tags_) {
        if (!tags_list.empty()) tags_list += ", ";
        tags_list += pair.first;
      }

      if (known_tags_sensor_ != nullptr) {
        known_tags_sensor_->publish_state(tags_list);
      }

      // Log event
      ESP_LOGI(TAG, "Tag scanned - ID: %s, Time: %s, Total scans: %d",
               tag_id.c_str(), time_str, scan_count_);

      // Log event for Home Assistant to pick up
      ESP_LOGW("esphome.fdx_tag_scanned", "tag_id=%s,country=%d,timestamp=%s,count=%d",
               tag_id.c_str(), country_code, time_str, scan_count_);
    } else {
      ESP_LOGI(TAG, "Tag detected - Country: %03d, ID: %012llu (waiting for time sync)",
               country_code, (unsigned long long)national_id);
    }
  }

  // Auto-clear detection after 2 seconds
  if (tag_detected_sensor_ != nullptr) {
    set_timeout(2000, [this]() {
      tag_detected_sensor_->publish_state(false);
    });
  }
}

}  // namespace fdx_reader
}  // namespace esphome
