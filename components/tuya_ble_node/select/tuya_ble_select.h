#pragma once

#include "esphome/core/component.h"
#include "esphome/components/select/select.h"
#include "../tuya_ble_node.h"

namespace esphome {
namespace tuya_ble_node {

// A Tuya enum datapoint: option N in the list is enum value N.
class TuyaBLESelect : public select::Select, public Component {
 public:
  void set_dp_id(uint8_t dp_id) { this->dp_id_ = dp_id; }
  void register_node(TuyaBLENode *node) {
    this->node_ = node;
    this->node_->add_dp_select(this->dp_id_, this);
  }

 protected:
  void control(size_t index) override {
    if (this->node_ != nullptr) {
      this->node_->send_dp_enum(this->dp_id_, (uint8_t) index);
    }
    this->publish_state(index);
  }

  uint8_t dp_id_{0};
  TuyaBLENode *node_{nullptr};
};

}  // namespace tuya_ble_node
}  // namespace esphome
