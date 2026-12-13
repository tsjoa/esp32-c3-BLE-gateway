#pragma once

#include <deque>
#include <map>
#include <string>
#include <vector>
#include "esphome/core/log.h"
#include "esphome/core/component.h"
#include "esphome/components/md5/md5.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/number/number.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/select/select.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/tuya_ble_tracker/common.h"
#include "esphome/components/tuya_ble_tracker/tuya_ble_tracker.h"

namespace esphome {
namespace tuya_ble_node {

using namespace esphome::tuya_ble;
using md5::MD5Digest;

struct DPSensorEntry {
  uint8_t dp_id;
  float scale;
  sensor::Sensor *sensor;
};

struct DPSwitchEntry {
  uint8_t dp_id;
  switch_::Switch *switch_obj;
};

struct DPTextEntry {
  uint8_t dp_id;
  std::vector<std::string> options;  // enum index -> text; empty = show the number
  text_sensor::TextSensor *text_obj;
};

struct DPNumberEntry {
  uint8_t dp_id;
  number::Number *number_obj;
};

// Tuya datapoint types
static const uint8_t DP_TYPE_BOOL = 0x01;
static const uint8_t DP_TYPE_VALUE = 0x02;
static const uint8_t DP_TYPE_ENUM = 0x04;

struct DPSelectEntry {
  uint8_t dp_id;
  select::Select *select_obj;
};

class TuyaBLENode : public TYBLENode, public Component {
  
  std::deque<struct TYBLECommand> command_queue;
  std::vector<DPSensorEntry> dp_sensors_;
  std::vector<DPSwitchEntry> dp_switches_;
  std::vector<DPNumberEntry> dp_numbers_;
  std::vector<DPTextEntry> dp_texts_;
  std::vector<DPSelectEntry> dp_selects_;
  // Every DP the device has reported: dp id -> "type:value" text.
  std::map<uint8_t, std::string> dp_seen_;
  text_sensor::TextSensor *dp_dump_sensor_{nullptr};
  binary_sensor::BinarySensor *connected_sensor_{nullptr};
  sensor::Sensor *rssi_sensor_{nullptr};
  public:
    bool has_command();

    bool has_session_key();

    void issue_command();

    void set_device_id(std::string device_id);

    void set_local_key(const char *local_key);

    void set_max_queued(uint8_t max);

    void set_uuid(std::string uuid);

    void pair();

    void request_info();

    void request_status();

    void reset_session_key();

    void toggle(bool value) override;

    void send_dp_bool(uint8_t dp_id, bool value) override;

    // Send a 4-byte integer (Tuya "value") datapoint.
    void send_dp_value(uint8_t dp_id, int32_t value);

    // Send a 1-byte enum datapoint.
    void send_dp_enum(uint8_t dp_id, uint8_t value);

    // Send one or more encoded datapoints in a single command frame,
    // so the device applies them together.
    void send_dps(const std::vector<unsigned char> &payload);

    static void append_dp_bool(std::vector<unsigned char> &payload, uint8_t dp_id, bool value);
    static void append_dp_value(std::vector<unsigned char> &payload, uint8_t dp_id, int32_t value);

    void add_dp_sensor(uint8_t dp_id, float scale, sensor::Sensor *s) {
      dp_sensors_.push_back({dp_id, scale, s});
    }

    void add_dp_switch(uint8_t dp_id, switch_::Switch *s) {
      dp_switches_.push_back({dp_id, s});
    }

    void add_dp_select(uint8_t dp_id, select::Select *s) {
      dp_selects_.push_back({dp_id, s});
    }

    void add_dp_text(uint8_t dp_id, std::vector<std::string> options, text_sensor::TextSensor *t) {
      dp_texts_.push_back({dp_id, options, t});
    }

    // A text sensor listing every DP the device has reported, known or not.
    void set_dp_dump_sensor(text_sensor::TextSensor *t) { this->dp_dump_sensor_ = t; }

    bool is_connected() const { return this->is_paired; }

    void add_dp_number(uint8_t dp_id, number::Number *n) {
      dp_numbers_.push_back({dp_id, n});
    }

    void set_connected_sensor(binary_sensor::BinarySensor *s) {
      this->connected_sensor_ = s;
    }

    void set_rssi_sensor(sensor::Sensor *s) {
      this->rssi_sensor_ = s;
    }
    int get_rssi() const { return this->rssi; }

    void on_rssi_updated(int rssi_val) override {
      this->rssi = rssi_val;
      if (this->rssi_sensor_ != nullptr && rssi_val != 0) {
        this->rssi_sensor_->publish_state(rssi_val);
      }
    }

    void on_connection_state(bool connected) override {
      this->is_paired = connected;
      if (this->connected_sensor_ != nullptr) {
        this->connected_sensor_->publish_state(connected);
      }
    }

    void on_dp_received(uint8_t dp_id, uint8_t type, uint16_t len, const unsigned char *value) override {
      if(len == 0) return;

      this->record_dp_(dp_id, type, len, value);
      
      // Handle boolean switches (len == 1)
      for(auto &sw : dp_switches_) {
        if(sw.dp_id == dp_id && type == DP_TYPE_BOOL) {
          sw.switch_obj->publish_state(value[0] != 0);
        }
      }

      // Handle numerical sensors (len up to 4)
      if(len <= 4) {
        int32_t raw = 0;
        for(uint16_t i = 0; i < len; i++) raw = (raw << 8) | value[i];
        for(auto &e : dp_sensors_) {
          if(e.dp_id == dp_id) e.sensor->publish_state(raw * e.scale);
        }
        for(auto &t : dp_texts_) {
          if(t.dp_id == dp_id) {
            if(raw >= 0 && (size_t) raw < t.options.size()) {
              t.text_obj->publish_state(t.options[raw]);
            } else {
              t.text_obj->publish_state(std::to_string(raw));
            }
          }
        }
        if(type == DP_TYPE_ENUM) {
          for(auto &e : dp_selects_) {
            if(e.dp_id == dp_id) {
              if(raw >= 0 && (size_t) raw < e.select_obj->size()) e.select_obj->publish_state((size_t) raw);
            }
          }
        }
        // Numbers (such as run times) are not updated from device reports:
        // the timer resets its run time to 0 after every run, and the value
        // set in Home Assistant must stay, since it is sent with every "open".
        for(auto &n : dp_numbers_) {
          if(n.dp_id == dp_id) {
            ESP_LOGD("tuya_ble_node", "DP %d reported by device: %d (setting kept at %.0f)", dp_id, raw, n.number_obj->state);
          }
        }
      }
    }

    void register_client(TYBLEClient *client) {
      ESP_LOGD("tuya_ble_node", "Client registered in node!");
      this->client = client;
      this->has_client = true;
    }

  protected:
    void record_dp_(uint8_t dp_id, uint8_t type, uint16_t len, const unsigned char *value) {
      std::string v;
      if(type == 0x03) {  // string
        v = "str:" + std::string((const char *) value, len);
      } else if(len <= 4) {
        int32_t raw = 0;
        for(uint16_t i = 0; i < len; i++) raw = (raw << 8) | value[i];
        const char *t = type == 0x01 ? "bool" : type == 0x02 ? "value" : type == 0x04 ? "enum" : type == 0x05 ? "bitmap" : "raw";
        v = std::string(t) + ":" + std::to_string(raw);
      } else {
        v = "raw:" + binary_to_string((unsigned char *) value, len);
      }
      ESP_LOGD("tuya_ble_node", "Timer DP %d = %s", dp_id, v.c_str());
      auto it = this->dp_seen_.find(dp_id);
      if(it != this->dp_seen_.end() && it->second == v) return;
      this->dp_seen_[dp_id] = v;
      if(this->dp_dump_sensor_ != nullptr) {
        std::string dump;
        for(auto &e : this->dp_seen_) {
          if(!dump.empty()) dump += " ";
          dump += std::to_string(e.first) + "=" + e.second;
        }
        if(dump.size() > 255) dump = dump.substr(0, 252) + "...";  // HA state limit
        this->dp_dump_sensor_->publish_state(dump);
      }
    }

    TYBLEClient *client;
    bool has_client = false;
    uint8_t max_queued = 1;

    void enqueue_command(TYBLECommand *command);
};

}  // namespace tuya_ble_node
}  // namespace esphome
