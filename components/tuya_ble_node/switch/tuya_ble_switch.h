#pragma once

#include <cmath>
#include "esphome/core/component.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/tuya_ble_tracker/common.h"
#include "../tuya_ble_node.h"
#include "../number/tuya_ble_number.h"

namespace esphome {
namespace tuya_ble_node {

class TuyaBLESwitch : public switch_::Switch, public Component {
 public:
  void set_dp_id(uint8_t dp_id) { this->dp_id_ = dp_id; }
  void register_node(TuyaBLENode *node) {
    this->node_ = node;
    this->node_->add_dp_switch(this->dp_id_, this);
  }
  // Optional: a run-time number. Turning the switch on then sends the run time
  // in the same command, so the device itself switches off when it runs out.
  void set_run_time_number(TuyaBLENumber *n) { this->run_time_ = n; }

 protected:
  void write_state(bool state) override {
    if (this->node_ == nullptr) return;

    if (state && this->run_time_ != nullptr && this->run_time_->has_state() &&
        !std::isnan(this->run_time_->state) && this->run_time_->state > 0) {
      int32_t run_time = (int32_t) this->run_time_->state;
      ESP_LOGI("tuya_ble_switch", "DP %d ON with run time DP %d = %d", this->dp_id_,
               this->run_time_->get_dp_id(), run_time);
      std::vector<unsigned char> payload;
      TuyaBLENode::append_dp_value(payload, this->run_time_->get_dp_id(), run_time);
      TuyaBLENode::append_dp_bool(payload, this->dp_id_, true);
      this->node_->send_dps(payload);
    } else {
      this->node_->send_dp_bool(this->dp_id_, state);
    }
    this->publish_state(state);
  }

  uint8_t dp_id_{0};
  TuyaBLENode *node_{nullptr};
  TuyaBLENumber *run_time_{nullptr};
};

}  // namespace tuya_ble_node
}  // namespace esphome
