#pragma once

#include "esphome/core/component.h"
#include "esphome/core/preferences.h"
#include "esphome/components/number/number.h"
#include "../tuya_ble_node.h"

namespace esphome {
namespace tuya_ble_node {

// A Tuya "value" datapoint, such as a valve's run time in minutes.
// The value set here is the source of truth: it is kept in flash across
// reboots, and values the device reports back do not overwrite it.
class TuyaBLENumber : public number::Number, public Component {
 public:
  void set_dp_id(uint8_t dp_id) { this->dp_id_ = dp_id; }
  void set_initial_value(float v) { this->initial_value_ = v; }
  void register_node(TuyaBLENode *node) {
    this->node_ = node;
    this->node_->add_dp_number(this->dp_id_, this);
  }
  uint8_t get_dp_id() const { return this->dp_id_; }

  void setup() override {
    float value = this->initial_value_;
    this->pref_ = global_preferences->make_preference<float>(this->get_preference_hash());
    float stored;
    if (this->pref_.load(&stored) && !std::isnan(stored)) {
      value = stored;
    }
    this->publish_state(value);
  }

  float get_setup_priority() const override { return setup_priority::DATA; }

 protected:
  void control(float value) override {
    if (this->node_ != nullptr) {
      this->node_->send_dp_value(this->dp_id_, (int32_t) value);
    }
    this->pref_.save(&value);
    this->publish_state(value);
  }

  uint8_t dp_id_{0};
  float initial_value_{0};
  TuyaBLENode *node_{nullptr};
  ESPPreferenceObject pref_;
};

}  // namespace tuya_ble_node
}  // namespace esphome
