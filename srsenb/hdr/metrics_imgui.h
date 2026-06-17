/**
 * Copyright 2013-2023 Software Radio Systems Limited
 *
 * This file is part of srsRAN.
 *
 * srsRAN is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as
 * published by the Free Software Foundation, either version 3 of
 * the License, or (at your option) any later version.
 *
 * srsRAN is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * A copy of the GNU Affero General Public License can be found in
 * the LICENSE file in the top-level directory of this distribution
 * and at http://www.gnu.org/licenses/.
 *
 */

#ifndef SRSENB_METRICS_IMGUI_H
#define SRSENB_METRICS_IMGUI_H

#include "srsran/interfaces/enb_metrics_interface.h"

#include <array>
#include <atomic>
#include <string>
#include <mutex>
#include <thread>
#include <vector>

namespace srsenb {

class metrics_imgui : public srsran::metrics_listener<enb_metrics_t>
{
public:
  explicit metrics_imgui(bool enabled_);
  ~metrics_imgui();

  void set_metrics(const enb_metrics_t& m, const uint32_t period_usec) override;
  void stop();
  static constexpr size_t history_capacity = 90;

  struct ue_gui_state_t {
    uint16_t rnti            = 0;
    uint32_t pci             = 0;
    int      rrc_state       = 0;
    float    dl_mbps         = 0.0f;
    float    ul_mbps         = 0.0f;
    float    dl_bler         = 0.0f;
    float    ul_bler         = 0.0f;
    float    dl_cqi          = 0.0f;
    float    dl_mcs          = 0.0f;
    float    ul_mcs          = 0.0f;
    float    ul_sinr         = 0.0f;
    float    ul_rssi         = 0.0f;
    float    rsrp_dbm        = 0.0f;
    float    rsrq_db         = 0.0f;
    float    dl_latency_ms   = 0.0f;
    float    ul_latency_ms   = 0.0f;
    float    dl_retx_proxy   = 0.0f;
    float    ul_retx_proxy   = 0.0f;
    float    dl_harq_retx    = 0.0f;
    float    ul_harq_retx    = 0.0f;
    float    dl_prb          = 0.0f;
    float    ul_prb          = 0.0f;
    uint32_t dl_buffer_bytes = 0;
    uint32_t ul_buffer_bytes = 0;
    bool     rsrp_valid      = false;
    bool     rsrq_valid      = false;
    std::array<float, history_capacity> dl_history = {};
    std::array<float, history_capacity> ul_history = {};
    std::array<float, history_capacity> latency_history = {};
    std::array<float, history_capacity> bler_history    = {};
    std::array<float, history_capacity> retx_history    = {};
    std::array<float, history_capacity> cqi_history     = {};
    int                                 history_size = 0;
  };

  struct gui_state_t {
    float connected_ues = 0.0f;
    float dl_mbps       = 0.0f;
    float ul_mbps       = 0.0f;
    float dl_tb         = 0.0f;
    float ul_tb         = 0.0f;
    float rach_count    = 0.0f;
    float pci           = 0.0f;
    float ul_rssi       = 0.0f;
    float ul_sinr       = 0.0f;
    float connections   = 0.0f;
    float avg_dl_latency_ms = 0.0f;
    float avg_ul_latency_ms = 0.0f;
    float avg_dl_bler       = 0.0f;
    float avg_ul_bler       = 0.0f;
    float total_dl_harq_retx = 0.0f;
    float total_ul_harq_retx = 0.0f;
    float total_dl_prb       = 0.0f;
    float total_ul_prb       = 0.0f;
    float avg_cqi           = 0.0f;
    float avg_rsrp_dbm      = 0.0f;
    float avg_rsrq_db       = 0.0f;
    std::array<float, history_capacity> dl_history = {};
    std::array<float, history_capacity> ul_history = {};
    std::array<float, history_capacity> latency_history = {};
    std::array<float, history_capacity> bler_history    = {};
    std::array<float, history_capacity> retx_history    = {};
    std::array<float, history_capacity> cqi_history     = {};
    int                                 history_size = 0;
    uint16_t                            selected_rnti = 0;
    std::vector<ue_gui_state_t>         ues;
  };

private:
  void update_snapshot(const enb_metrics_t& m);
  void push_sample(float dl_mbps, float ul_mbps, float latency_ms, float bler_pct, float retx_count, float cqi);
  void run_gui();

private:
  bool              enabled = false;
  std::atomic<bool> running = {false};
  std::thread       gui_thread;
  std::mutex        mutex;
  gui_state_t       state = {};
};

} // namespace srsenb

#endif // SRSENB_METRICS_IMGUI_H
