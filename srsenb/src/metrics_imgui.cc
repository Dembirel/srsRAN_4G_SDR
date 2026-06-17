#include "srsenb/hdr/metrics_imgui.h"

#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_sdlrenderer2.h"
#include "imgui.h"

#include <SDL.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace srsenb {

namespace {

float safe_bitrate_bps(int bits, uint32_t nof_tti)
{
  if (bits <= 0 || nof_tti == 0) {
    return 0.0f;
  }
  return static_cast<float>(bits) / (static_cast<float>(nof_tti) * 1e-3f);
}

float safe_bler_percent(int errors, int total)
{
  if (errors <= 0 || total <= 0) {
    return 0.0f;
  }
  return 100.0f * static_cast<float>(errors) / static_cast<float>(total);
}

const char* to_rrc_state_label(int state)
{
  switch (static_cast<rrc_state_t>(state)) {
    case RRC_STATE_IDLE:
      return "IDLE";
    case RRC_STATE_WAIT_FOR_CON_SETUP_COMPLETE:
      return "WAIT_SETUP";
    case RRC_STATE_WAIT_FOR_CON_REEST_COMPLETE:
      return "WAIT_REEST";
    case RRC_STATE_WAIT_FOR_SECURITY_MODE_COMPLETE:
      return "WAIT_SEC";
    case RRC_STATE_WAIT_FOR_UE_CAP_INFO:
      return "WAIT_CAP";
    case RRC_STATE_WAIT_FOR_UE_CAP_INFO_ENDC:
      return "WAIT_CAP_ENDC";
    case RRC_STATE_WAIT_FOR_CON_RECONF_COMPLETE:
      return "WAIT_RECONF";
    case RRC_STATE_REESTABLISHMENT_COMPLETE:
      return "REEST_DONE";
    case RRC_STATE_REGISTERED:
      return "REGISTERED";
    case RRC_STATE_RELEASE_REQUEST:
      return "RELEASING";
    default:
      return "UNKNOWN";
  }
}

float positive_or_zero(float value)
{
  return std::isfinite(value) ? std::max(0.0f, value) : 0.0f;
}

void apply_custom_style()
{
  ImGuiStyle& style = ImGui::GetStyle();
  style.WindowRounding    = 14.0f;
  style.ChildRounding     = 12.0f;
  style.FrameRounding     = 10.0f;
  style.PopupRounding     = 10.0f;
  style.ScrollbarRounding = 10.0f;
  style.GrabRounding      = 10.0f;
  style.TabRounding       = 10.0f;
  style.WindowPadding     = ImVec2(14.0f, 14.0f);
  style.FramePadding      = ImVec2(10.0f, 7.0f);
  style.ItemSpacing       = ImVec2(10.0f, 10.0f);
  style.ItemInnerSpacing  = ImVec2(8.0f, 6.0f);
  style.CellPadding       = ImVec2(8.0f, 6.0f);

  ImVec4* colors = style.Colors;
  colors[ImGuiCol_WindowBg]         = ImVec4(0.07f, 0.09f, 0.13f, 0.98f);
  colors[ImGuiCol_ChildBg]          = ImVec4(0.10f, 0.12f, 0.17f, 0.92f);
  colors[ImGuiCol_PopupBg]          = ImVec4(0.08f, 0.10f, 0.14f, 0.98f);
  colors[ImGuiCol_Border]           = ImVec4(0.25f, 0.34f, 0.42f, 0.45f);
  colors[ImGuiCol_FrameBg]          = ImVec4(0.15f, 0.19f, 0.25f, 0.90f);
  colors[ImGuiCol_FrameBgHovered]   = ImVec4(0.21f, 0.29f, 0.37f, 0.95f);
  colors[ImGuiCol_FrameBgActive]    = ImVec4(0.24f, 0.33f, 0.43f, 0.95f);
  colors[ImGuiCol_TitleBg]          = ImVec4(0.06f, 0.08f, 0.11f, 1.00f);
  colors[ImGuiCol_TitleBgActive]    = ImVec4(0.08f, 0.11f, 0.15f, 1.00f);
  colors[ImGuiCol_MenuBarBg]        = ImVec4(0.09f, 0.11f, 0.15f, 0.98f);
  colors[ImGuiCol_Header]           = ImVec4(0.17f, 0.26f, 0.34f, 0.88f);
  colors[ImGuiCol_HeaderHovered]    = ImVec4(0.22f, 0.34f, 0.46f, 0.92f);
  colors[ImGuiCol_HeaderActive]     = ImVec4(0.18f, 0.41f, 0.57f, 0.95f);
  colors[ImGuiCol_Button]           = ImVec4(0.16f, 0.42f, 0.51f, 0.88f);
  colors[ImGuiCol_ButtonHovered]    = ImVec4(0.20f, 0.51f, 0.62f, 0.95f);
  colors[ImGuiCol_ButtonActive]     = ImVec4(0.14f, 0.37f, 0.46f, 1.00f);
  colors[ImGuiCol_Tab]              = ImVec4(0.11f, 0.16f, 0.22f, 0.95f);
  colors[ImGuiCol_TabHovered]       = ImVec4(0.17f, 0.27f, 0.37f, 0.95f);
  colors[ImGuiCol_TabActive]        = ImVec4(0.15f, 0.36f, 0.50f, 0.95f);
  colors[ImGuiCol_PlotLines]        = ImVec4(0.36f, 0.82f, 0.84f, 1.00f);
  colors[ImGuiCol_PlotLinesHovered] = ImVec4(0.96f, 0.79f, 0.30f, 1.00f);
  colors[ImGuiCol_TableHeaderBg]    = ImVec4(0.10f, 0.15f, 0.22f, 1.00f);
  colors[ImGuiCol_TableRowBg]       = ImVec4(0.06f, 0.08f, 0.11f, 0.00f);
  colors[ImGuiCol_TableRowBgAlt]    = ImVec4(0.13f, 0.16f, 0.21f, 0.35f);
  colors[ImGuiCol_Text]             = ImVec4(0.91f, 0.94f, 0.98f, 1.00f);
  colors[ImGuiCol_TextDisabled]     = ImVec4(0.55f, 0.61f, 0.68f, 1.00f);
}

void configure_fonts()
{
  ImGuiIO& io = ImGui::GetIO();
  io.Fonts->Clear();

  const ImWchar* glyph_ranges = io.Fonts->GetGlyphRangesCyrillic();
  ImFont*        font         = io.Fonts->AddFontFromFileTTF("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                                                     17.0f,
                                                     nullptr,
                                                     glyph_ranges);

  if (font == nullptr) {
    io.Fonts->AddFontDefault();
  } else {
    io.FontDefault = font;
  }
}

void draw_kpi_card(const char* title, const char* value, const char* subtitle, float width)
{
  ImGui::BeginChild(title,
                    ImVec2(width, 128.0f),
                    true,
                    ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
  ImGui::TextColored(ImVec4(0.53f, 0.77f, 0.95f, 1.0f), "%s", title);
  ImGui::Dummy(ImVec2(0.0f, 2.0f));
  ImGui::TextWrapped("%s", value);
  if (subtitle != nullptr && subtitle[0] != '\0') {
    ImGui::Dummy(ImVec2(0.0f, 2.0f));
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::PushTextWrapPos();
    ImGui::TextUnformatted(subtitle);
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
  }
  ImGui::EndChild();
}

void format_float(char* buffer, size_t size, float value, const char* suffix, int decimals = 1)
{
  if (!std::isfinite(value)) {
    snprintf(buffer, size, "N/A");
    return;
  }
  snprintf(buffer, size, "%.*f%s", decimals, value, suffix);
}

void draw_history_plot(const char*        plot_id,
                       const char*        right_label,
                       const float*       values,
                       int                count,
                       float              min_value,
                       float              max_value,
                       const ImVec2&      size,
                       const char*        value_suffix,
                       int                decimals)
{
  const float panel_height = size.y + 34.0f;
  ImGui::BeginChild(plot_id, ImVec2(size.x, panel_height), true);

  const float axis_width  = 76.0f;
  const float bottom_pad  = 24.0f;
  const float right_pad   = 10.0f;
  const float plot_height = std::max(48.0f, size.y);
  const float plot_width  = std::max(120.0f, ImGui::GetContentRegionAvail().x - axis_width - right_pad);

  ImVec2 origin = ImGui::GetCursorScreenPos();
  ImGui::SetCursorScreenPos(ImVec2(origin.x + axis_width, origin.y));
  ImGui::PlotLines("##plot",
                   values,
                   count,
                   0,
                   nullptr,
                   min_value,
                   max_value,
                   ImVec2(plot_width, plot_height));

  ImVec2 plot_min = ImGui::GetItemRectMin();
  ImVec2 plot_max = ImGui::GetItemRectMax();
  auto*  draw     = ImGui::GetWindowDrawList();
  const ImU32 text_color = ImGui::GetColorU32(ImVec4(0.91f, 0.94f, 0.98f, 0.96f));
  const ImU32 sub_color  = ImGui::GetColorU32(ImVec4(0.55f, 0.61f, 0.68f, 1.0f));

  char top[32];
  char mid[32];
  char low[32];
  const float mid_value = min_value + (max_value - min_value) * 0.5f;
  snprintf(top, sizeof(top), "%.*f%s", decimals, max_value, value_suffix);
  snprintf(mid, sizeof(mid), "%.*f%s", decimals, mid_value, value_suffix);
  snprintf(low, sizeof(low), "%.*f%s", decimals, min_value, value_suffix);

  ImVec2 top_sz = ImGui::CalcTextSize(top);
  ImVec2 mid_sz = ImGui::CalcTextSize(mid);
  ImVec2 low_sz = ImGui::CalcTextSize(low);
  const float y_label_x = std::max(origin.x + 2.0f, plot_min.x - 10.0f - std::max({top_sz.x, mid_sz.x, low_sz.x}));
  draw->AddText(ImVec2(y_label_x, plot_min.y - 2.0f), sub_color, top);
  draw->AddText(ImVec2(y_label_x, plot_min.y + plot_height * 0.5f - mid_sz.y * 0.5f), sub_color, mid);
  draw->AddText(ImVec2(y_label_x, plot_max.y - low_sz.y), sub_color, low);

  ImVec2 badge_sz = ImGui::CalcTextSize(right_label);
  draw->AddText(ImVec2(plot_max.x - badge_sz.x - 8.0f, plot_min.y + 8.0f), text_color, right_label);

  const int last_idx = std::max(0, count - 1);
  const int mid_idx  = count > 1 ? last_idx / 2 : 0;
  char      tick0[16];
  char      tick1[16];
  char      tick2[16];
  snprintf(tick0, sizeof(tick0), "%d", 0);
  snprintf(tick1, sizeof(tick1), "%d", mid_idx);
  snprintf(tick2, sizeof(tick2), "%d", last_idx);

  ImVec2 t0 = ImGui::CalcTextSize(tick0);
  ImVec2 t1 = ImGui::CalcTextSize(tick1);
  ImVec2 t2 = ImGui::CalcTextSize(tick2);
  const float tick_y = plot_max.y + 6.0f;
  draw->AddText(ImVec2(plot_min.x, tick_y), sub_color, tick0);
  draw->AddText(ImVec2(plot_min.x + plot_width * 0.5f - t1.x * 0.5f, tick_y), sub_color, tick1);
  draw->AddText(ImVec2(plot_max.x - t2.x, tick_y), sub_color, tick2);

  ImGui::Dummy(ImVec2(axis_width + plot_width, plot_height + bottom_pad));
  ImGui::EndChild();
}

float calc_ue_history_panel_height()
{
  const ImGuiStyle& style            = ImGui::GetStyle();
  const float       header_height    = ImGui::GetTextLineHeightWithSpacing() * 4.5f;
  const float       plot_dl_height   = 52.0f + 34.0f;
  const float       plot_ul_height   = 52.0f + 34.0f;
  const float       plot_lat_height  = 40.0f + 34.0f;
  const float       plot_bler_height = 40.0f + 34.0f;
  const float       plot_retx_height = 40.0f + 34.0f;
  const float       plot_spacing     = style.ItemSpacing.y * 5.0f;
  const float       padding          = style.WindowPadding.y * 2.0f + 16.0f;

  return header_height + plot_dl_height + plot_ul_height + plot_lat_height + plot_bler_height + plot_retx_height +
         plot_spacing + padding;
}

void draw_ue_history_panel(const srsenb::metrics_imgui::ue_gui_state_t& ue, float width)
{
  char panel_id[32];
  snprintf(panel_id, sizeof(panel_id), "UE 0x%04x", ue.rnti);
  const float panel_height = calc_ue_history_panel_height();

  ImGui::BeginChild(
      panel_id, ImVec2(width, panel_height), true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
  ImGui::TextColored(ImVec4(0.53f, 0.77f, 0.95f, 1.0f), "UE 0x%04x", ue.rnti);
  ImGui::SameLine();
  ImGui::TextDisabled("%s", to_rrc_state_label(ue.rrc_state));

  ImGui::Text("DL %.2f Mbps | UL %.2f Mbps | CQI %.1f", ue.dl_mbps, ue.ul_mbps, ue.dl_cqi);
  ImGui::Text("HARQ ReTX DL %.0f | UL %.0f", ue.dl_harq_retx, ue.ul_harq_retx);
  if (ue.rsrp_valid || ue.rsrq_valid) {
    ImGui::Text("RSRP %s | RSRQ %s",
                ue.rsrp_valid ? (std::to_string(ue.rsrp_dbm) + " dBm").c_str() : "N/A",
                ue.rsrq_valid ? (std::to_string(ue.rsrq_db) + " dB").c_str() : "N/A");
  } else {
    ImGui::TextDisabled("RSRP N/A | RSRQ N/A");
  }

  const float inner_width = ImGui::GetContentRegionAvail().x;
  const float dl_max =
      std::max(1.0f, *std::max_element(ue.dl_history.begin(), ue.dl_history.begin() + ue.history_size) + 1.0f);
  const float ul_max =
      std::max(1.0f, *std::max_element(ue.ul_history.begin(), ue.ul_history.begin() + ue.history_size) + 1.0f);
  const float latency_max =
      std::max(1.0f, *std::max_element(ue.latency_history.begin(), ue.latency_history.begin() + ue.history_size) + 1.0f);
  const float bler_max =
      std::max(5.0f, *std::max_element(ue.bler_history.begin(), ue.bler_history.begin() + ue.history_size) + 5.0f);
  const float retx_max =
      std::max(1.0f, *std::max_element(ue.retx_history.begin(), ue.retx_history.begin() + ue.history_size) + 1.0f);

  char plot_id[64];
  snprintf(plot_id, sizeof(plot_id), "UE DL 0x%04x", ue.rnti);
  draw_history_plot(
      plot_id, "DL", ue.dl_history.data(), ue.history_size, 0.0f, dl_max, ImVec2(inner_width, 52.0f), " Mbps", 1);
  snprintf(plot_id, sizeof(plot_id), "UE UL 0x%04x", ue.rnti);
  draw_history_plot(
      plot_id, "UL", ue.ul_history.data(), ue.history_size, 0.0f, ul_max, ImVec2(inner_width, 52.0f), " Mbps", 1);
  snprintf(plot_id, sizeof(plot_id), "UE Lat 0x%04x", ue.rnti);
  draw_history_plot(plot_id,
                    "Задержка",
                    ue.latency_history.data(),
                    ue.history_size,
                    0.0f,
                    latency_max,
                    ImVec2(inner_width, 40.0f),
                    " ms",
                    1);
  snprintf(plot_id, sizeof(plot_id), "UE BLER 0x%04x", ue.rnti);
  draw_history_plot(plot_id, "BLER", ue.bler_history.data(), ue.history_size, 0.0f, bler_max, ImVec2(inner_width, 40.0f), " %", 1);
  snprintf(plot_id, sizeof(plot_id), "UE ReTX 0x%04x", ue.rnti);
  draw_history_plot(
      plot_id, "ReTX", ue.retx_history.data(), ue.history_size, 0.0f, retx_max, ImVec2(inner_width, 40.0f), "", 0);
  ImGui::EndChild();
}

void draw_ue_monitor_tab(const srsenb::metrics_imgui::gui_state_t& snapshot)
{
  ImGui::TextColored(ImVec4(0.60f, 0.83f, 0.96f, 1.0f), "Окно по абонентам");
  ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
  ImGui::PushTextWrapPos();
  ImGui::TextUnformatted("Одна панель на каждого активного абонента. Порядок соответствует списку UE в eNB.");
  ImGui::PopTextWrapPos();
  ImGui::PopStyleColor();
  ImGui::Separator();

  if (snapshot.ues.empty()) {
    ImGui::TextUnformatted("Активных UE пока нет.");
    return;
  }

  const float spacing      = ImGui::GetStyle().ItemSpacing.x;
  const float viewport_w   = ImGui::GetContentRegionAvail().x;
  const float panel_width  = snapshot.ues.size() == 1 ? viewport_w - 4.0f : std::max(340.0f, viewport_w - 36.0f);
  const float total_width  = snapshot.ues.size() * panel_width + std::max<size_t>(0, snapshot.ues.size() - 1) * spacing;

  ImGui::BeginChild("ue_monitor_scroll",
                    ImVec2(0.0f, 0.0f),
                    false,
                    ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_AlwaysHorizontalScrollbar);
  ImGui::SetCursorPosX(std::max(0.0f, (viewport_w - total_width) * 0.5f));

  for (size_t idx = 0; idx < snapshot.ues.size(); ++idx) {
    draw_ue_history_panel(snapshot.ues[idx], panel_width);
    if (idx + 1 < snapshot.ues.size()) {
      ImGui::SameLine();
    }
  }

  ImGui::EndChild();
}

} // namespace

metrics_imgui::metrics_imgui(bool enabled_) : enabled(enabled_)
{
  if (!enabled) {
    return;
  }
  running    = true;
  gui_thread = std::thread(&metrics_imgui::run_gui, this);
}

metrics_imgui::~metrics_imgui()
{
  stop();
}

void metrics_imgui::stop()
{
  if (!enabled) {
    return;
  }
  running = false;
  if (gui_thread.joinable()) {
    gui_thread.join();
  }
}

void metrics_imgui::push_sample(float dl_mbps, float ul_mbps, float latency_ms, float bler_pct, float retx_count, float cqi)
{
  const auto store_sample = [&](int idx) {
    state.dl_history[idx]      = dl_mbps;
    state.ul_history[idx]      = ul_mbps;
    state.latency_history[idx] = latency_ms;
    state.bler_history[idx]    = bler_pct;
    state.retx_history[idx]    = retx_count;
    state.cqi_history[idx]     = cqi;
  };

  if (state.history_size < static_cast<int>(history_capacity)) {
    store_sample(state.history_size);
    state.history_size++;
    return;
  }

  for (size_t i = 1; i < history_capacity; ++i) {
    state.dl_history[i - 1]      = state.dl_history[i];
    state.ul_history[i - 1]      = state.ul_history[i];
    state.latency_history[i - 1] = state.latency_history[i];
    state.bler_history[i - 1]    = state.bler_history[i];
    state.retx_history[i - 1]    = state.retx_history[i];
    state.cqi_history[i - 1]     = state.cqi_history[i];
  }
  store_sample(static_cast<int>(history_capacity - 1));
}

void metrics_imgui::update_snapshot(const enb_metrics_t& m)
{
  std::lock_guard<std::mutex> lock(mutex);
  const float previous_connected_ues = state.connected_ues;
  state.connected_ues                = static_cast<float>(m.stack.rrc.ues.size());

  float    dl_rate_sum      = 0.0f;
  float    ul_rate_sum      = 0.0f;
  float    rssi_sum         = 0.0f;
  float    sinr_sum         = 0.0f;
  float    dl_latency_sum   = 0.0f;
  float    ul_latency_sum   = 0.0f;
  float    dl_bler_sum      = 0.0f;
  float    ul_bler_sum      = 0.0f;
  float    dl_harq_retx_sum = 0.0f;
  float    ul_harq_retx_sum = 0.0f;
  float    dl_prb_sum       = 0.0f;
  float    ul_prb_sum       = 0.0f;
  float    cqi_sum          = 0.0f;
  float    rsrp_sum         = 0.0f;
  float    rsrq_sum         = 0.0f;
  uint32_t radio_samples    = 0;
  uint32_t dl_latency_count = 0;
  uint32_t ul_latency_count = 0;
  uint32_t bler_count       = 0;
  uint32_t cqi_count        = 0;
  uint32_t rsrp_count       = 0;
  uint32_t rsrq_count       = 0;
  uint64_t dl_tb_sum        = 0;
  uint64_t ul_tb_sum        = 0;
  uint64_t rach_count_sum   = 0;
  float    pci              = 0.0f;
  const auto previous_ues   = state.ues;

  state.ues.clear();
  state.ues.reserve(m.stack.mac.ues.size());

  for (size_t i = 0; i < m.stack.mac.ues.size(); ++i) {
    const auto& mac_ue = m.stack.mac.ues[i];
    ue_gui_state_t ue_state = {};

    ue_state.rnti          = mac_ue.rnti;
    ue_state.pci           = mac_ue.pci;
    ue_state.dl_mbps       = safe_bitrate_bps(mac_ue.tx_brate, mac_ue.nof_tti) / 1e6f;
    ue_state.ul_mbps       = safe_bitrate_bps(mac_ue.rx_brate, mac_ue.nof_tti) / 1e6f;
    ue_state.dl_bler       = safe_bler_percent(mac_ue.tx_errors, mac_ue.tx_pkts);
    ue_state.ul_bler       = safe_bler_percent(mac_ue.rx_errors, mac_ue.rx_pkts);
    ue_state.dl_retx_proxy = static_cast<float>(mac_ue.tx_errors);
    ue_state.ul_retx_proxy = static_cast<float>(mac_ue.rx_errors);
    ue_state.dl_harq_retx  = static_cast<float>(mac_ue.dl_harq_retx);
    ue_state.ul_harq_retx  = static_cast<float>(mac_ue.ul_harq_retx);
    ue_state.dl_prb        = static_cast<float>(mac_ue.dl_prb);
    ue_state.ul_prb        = static_cast<float>(mac_ue.ul_prb);
    ue_state.dl_cqi        = positive_or_zero(mac_ue.dl_cqi);
    ue_state.dl_buffer_bytes = static_cast<uint32_t>(std::max(0, mac_ue.dl_buffer));
    ue_state.ul_buffer_bytes = static_cast<uint32_t>(std::max(0, mac_ue.ul_buffer));

    if (i < m.phy.size()) {
      ue_state.ul_sinr = m.phy[i].ul.pusch_sinr;
      ue_state.ul_rssi = m.phy[i].ul.pusch_rssi;
      ue_state.dl_mcs  = m.phy[i].dl.mcs;
      ue_state.ul_mcs  = m.phy[i].ul.mcs;
      if (std::isfinite(ue_state.ul_rssi)) {
        rssi_sum += ue_state.ul_rssi;
        radio_samples++;
      }
      if (std::isfinite(ue_state.ul_sinr)) {
        sinr_sum += ue_state.ul_sinr;
      }
    }

    if (i < m.stack.rrc.ues.size()) {
      ue_state.rrc_state  = static_cast<int>(m.stack.rrc.ues[i].state);
      ue_state.rsrp_valid = m.stack.rrc.ues[i].rsrp_valid;
      ue_state.rsrq_valid = m.stack.rrc.ues[i].rsrq_valid;
      ue_state.rsrp_dbm   = m.stack.rrc.ues[i].rsrp_dbm;
      ue_state.rsrq_db    = m.stack.rrc.ues[i].rsrq_db;
      if (ue_state.rsrp_valid) {
        rsrp_sum += ue_state.rsrp_dbm;
        rsrp_count++;
      }
      if (ue_state.rsrq_valid) {
        rsrq_sum += ue_state.rsrq_db;
        rsrq_count++;
      }
    }

    if (i < m.stack.rlc.ues.size() && i < m.stack.pdcp.ues.size() && i < m.stack.rrc.ues.size()) {
      const auto& drb_map      = m.stack.rrc.ues[i].drb_qci_map;
      const auto& rlc_bearers  = m.stack.rlc.ues[i].bearer;
      const auto& pdcp_bearers = m.stack.pdcp.ues[i].bearer;

      float    ue_dl_latency_sum = 0.0f;
      float    ue_ul_latency_sum = 0.0f;
      uint32_t ue_dl_samples     = 0;
      uint32_t ue_ul_samples     = 0;

      for (const auto& drb : drb_map) {
        if (drb.first >= SRSRAN_N_RADIO_BEARERS) {
          continue;
        }
        const auto& pdcp_bearer = pdcp_bearers[drb.first];
        const auto& rlc_bearer  = rlc_bearers[drb.first];
        ue_dl_latency_sum += static_cast<float>(pdcp_bearer.tx_notification_latency_ms);
        ue_ul_latency_sum += static_cast<float>(rlc_bearer.rx_latency_ms);
        ue_dl_samples++;
        ue_ul_samples++;
      }

      if (ue_dl_samples > 0) {
        ue_state.dl_latency_ms = ue_dl_latency_sum / static_cast<float>(ue_dl_samples);
        dl_latency_sum += ue_state.dl_latency_ms;
        dl_latency_count++;
      }
      if (ue_ul_samples > 0) {
        ue_state.ul_latency_ms = ue_ul_latency_sum / static_cast<float>(ue_ul_samples);
      }
    }

    if (ue_state.dl_latency_ms > 0.0f) {
      dl_latency_sum += ue_state.dl_latency_ms;
      dl_latency_count++;
    }
    if (ue_state.ul_latency_ms > 0.0f) {
      ul_latency_sum += ue_state.ul_latency_ms;
      ul_latency_count++;
    }

    dl_rate_sum += ue_state.dl_mbps;
    ul_rate_sum += ue_state.ul_mbps;
    dl_tb_sum += static_cast<uint64_t>(mac_ue.tx_pkts);
    ul_tb_sum += static_cast<uint64_t>(mac_ue.rx_pkts);
    dl_bler_sum += ue_state.dl_bler;
    ul_bler_sum += ue_state.ul_bler;
    dl_harq_retx_sum += ue_state.dl_harq_retx;
    ul_harq_retx_sum += ue_state.ul_harq_retx;
    dl_prb_sum += ue_state.dl_prb;
    ul_prb_sum += ue_state.ul_prb;
    cqi_sum += ue_state.dl_cqi;
    bler_count++;
    if (ue_state.dl_cqi > 0.0f) {
      cqi_count++;
    }

    auto previous_it =
        std::find_if(previous_ues.begin(), previous_ues.end(), [&](const ue_gui_state_t& prev) { return prev.rnti == ue_state.rnti; });
    if (previous_it != previous_ues.end()) {
      ue_state.dl_history              = previous_it->dl_history;
      ue_state.ul_history              = previous_it->ul_history;
      ue_state.latency_history         = previous_it->latency_history;
      ue_state.bler_history            = previous_it->bler_history;
      ue_state.retx_history            = previous_it->retx_history;
      ue_state.cqi_history             = previous_it->cqi_history;
      ue_state.history_size            = previous_it->history_size;
    }
    int sample_idx = 0;
    if (ue_state.history_size < static_cast<int>(history_capacity)) {
      sample_idx = ue_state.history_size++;
    } else {
      for (size_t j = 1; j < history_capacity; ++j) {
        ue_state.dl_history[j - 1]      = ue_state.dl_history[j];
        ue_state.ul_history[j - 1]      = ue_state.ul_history[j];
        ue_state.latency_history[j - 1] = ue_state.latency_history[j];
        ue_state.bler_history[j - 1]    = ue_state.bler_history[j];
        ue_state.retx_history[j - 1]    = ue_state.retx_history[j];
        ue_state.cqi_history[j - 1]     = ue_state.cqi_history[j];
      }
      sample_idx = static_cast<int>(history_capacity - 1);
    }
    ue_state.dl_history[sample_idx]      = ue_state.dl_mbps;
    ue_state.ul_history[sample_idx]      = ue_state.ul_mbps;
    ue_state.latency_history[sample_idx] = std::max(ue_state.dl_latency_ms, ue_state.ul_latency_ms);
    ue_state.bler_history[sample_idx]    = std::max(ue_state.dl_bler, ue_state.ul_bler);
    ue_state.retx_history[sample_idx]    = ue_state.dl_harq_retx + ue_state.ul_harq_retx;
    ue_state.cqi_history[sample_idx]     = ue_state.dl_cqi;

    pci = static_cast<float>(mac_ue.pci);
    state.ues.push_back(ue_state);
  }

  for (const auto& cc : m.stack.mac.cc_info) {
    rach_count_sum += cc.cc_rach_counter;
  }

  state.dl_mbps          = dl_rate_sum;
  state.ul_mbps          = ul_rate_sum;
  state.dl_tb            = static_cast<float>(dl_tb_sum);
  state.ul_tb            = static_cast<float>(ul_tb_sum);
  state.rach_count       = static_cast<float>(rach_count_sum);
  state.pci              = pci;
  state.ul_rssi          = radio_samples > 0 ? rssi_sum / static_cast<float>(radio_samples) : 0.0f;
  state.ul_sinr          = radio_samples > 0 ? sinr_sum / static_cast<float>(radio_samples) : 0.0f;
  state.avg_dl_latency_ms = dl_latency_count > 0 ? dl_latency_sum / static_cast<float>(dl_latency_count) : 0.0f;
  state.avg_ul_latency_ms = ul_latency_count > 0 ? ul_latency_sum / static_cast<float>(ul_latency_count) : 0.0f;
  state.avg_dl_bler       = bler_count > 0 ? dl_bler_sum / static_cast<float>(bler_count) : 0.0f;
  state.avg_ul_bler       = bler_count > 0 ? ul_bler_sum / static_cast<float>(bler_count) : 0.0f;
  state.total_dl_harq_retx = dl_harq_retx_sum;
  state.total_ul_harq_retx = ul_harq_retx_sum;
  state.total_dl_prb       = dl_prb_sum;
  state.total_ul_prb       = ul_prb_sum;
  state.avg_cqi           = cqi_count > 0 ? cqi_sum / static_cast<float>(cqi_count) : 0.0f;
  state.avg_rsrp_dbm      = rsrp_count > 0 ? rsrp_sum / static_cast<float>(rsrp_count) : 0.0f;
  state.avg_rsrq_db       = rsrq_count > 0 ? rsrq_sum / static_cast<float>(rsrq_count) : 0.0f;

  if (previous_connected_ues == 0.0f && state.connected_ues > 0.0f) {
    state.connections += 1.0f;
  }
  if (state.selected_rnti == 0 && !state.ues.empty()) {
    state.selected_rnti = state.ues.front().rnti;
  } else if (!state.ues.empty()) {
    const bool selected_exists =
        std::any_of(state.ues.begin(), state.ues.end(), [&](const ue_gui_state_t& ue) { return ue.rnti == state.selected_rnti; });
    if (!selected_exists) {
      state.selected_rnti = state.ues.front().rnti;
    }
  } else {
    state.selected_rnti = 0;
  }
  push_sample(state.dl_mbps,
              state.ul_mbps,
              std::max(state.avg_dl_latency_ms, state.avg_ul_latency_ms),
              std::max(state.avg_dl_bler, state.avg_ul_bler),
              state.total_dl_harq_retx + state.total_ul_harq_retx,
              state.avg_cqi);
}

void metrics_imgui::set_metrics(const enb_metrics_t& m, const uint32_t period_usec)
{
  (void)period_usec;
  if (!enabled || !running.load()) {
    return;
  }
  update_snapshot(m);
}

void metrics_imgui::run_gui()
{
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
    return;
  }

  SDL_Window* window = SDL_CreateWindow("srsENB KPI monitor",
                                        SDL_WINDOWPOS_CENTERED,
                                        SDL_WINDOWPOS_CENTERED,
                                        1880,
                                        980,
                                        SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
  if (window == nullptr) {
    SDL_Quit();
    return;
  }

  SDL_Renderer* renderer =
      SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (renderer == nullptr) {
    SDL_DestroyWindow(window);
    SDL_Quit();
    return;
  }

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  configure_fonts();
  apply_custom_style();

  ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
  ImGui_ImplSDLRenderer2_Init(renderer);

  while (running.load()) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      ImGui_ImplSDL2_ProcessEvent(&event);
      if (event.type == SDL_QUIT) {
        running = false;
      }
    }

    gui_state_t snapshot = {};
    {
      std::lock_guard<std::mutex> lock(mutex);
      snapshot = state;
    }

    ImGui_ImplSDL2_NewFrame();
    ImGui_ImplSDLRenderer2_NewFrame();
    ImGui::NewFrame();

    ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(1840, 920), ImGuiCond_FirstUseEver);
    ImGui::Begin("srsENB Monitor");
    ImGui::TextColored(ImVec4(0.60f, 0.83f, 0.96f, 1.0f), "Монитор LTE eNB");
    ImGui::TextDisabled("Переключение между общей сводкой и монитором абонентов.");
    ImGui::Separator();

    if (ImGui::BeginTabBar("monitor_tabs")) {
      if (ImGui::BeginTabItem("Сводка eNB")) {
        char card_buffer[64];
        char mixed_card[96];
        const float available_width = ImGui::GetContentRegionAvail().x;
        const float card_width      = (available_width - 30.0f) / 4.0f;

        format_float(card_buffer, sizeof(card_buffer), snapshot.connected_ues, "", 0);
        draw_kpi_card("Подключено UE", card_buffer, "Число абонентов, которые сейчас видны в eNB.", card_width);
        ImGui::SameLine();

        format_float(card_buffer, sizeof(card_buffer), snapshot.dl_mbps, " Mbps", 2);
        draw_kpi_card("Нисходящий канал", card_buffer, "Суммарная скорость DL по всем подключенным UE.", card_width);
        ImGui::SameLine();

        format_float(card_buffer, sizeof(card_buffer), snapshot.ul_mbps, " Mbps", 2);
        draw_kpi_card("Восходящий канал", card_buffer, "Суммарная скорость UL по всем подключенным UE.", card_width);
        ImGui::SameLine();

        snprintf(mixed_card,
                 sizeof(mixed_card),
                 "%.1f / %.1f ms",
                 snapshot.avg_dl_latency_ms,
                 snapshot.avg_ul_latency_ms);
        draw_kpi_card("Задержка DL/UL", mixed_card, "Средняя задержка подтверждения PDCP и приема RLC.", card_width);

        format_float(card_buffer, sizeof(card_buffer), snapshot.avg_cqi, "", 1);
        draw_kpi_card("Средний CQI", card_buffer, "Средний wideband CQI по абонентам с отчетами.", card_width);
        ImGui::SameLine();

        snprintf(mixed_card, sizeof(mixed_card), "%.1f%% / %.1f%%", snapshot.avg_dl_bler, snapshot.avg_ul_bler);
        draw_kpi_card("BLER DL/UL", mixed_card, "Доля ошибочных транспортных блоков в DL и UL.", card_width);
        ImGui::SameLine();

        snprintf(mixed_card, sizeof(mixed_card), "%.0f / %.0f", snapshot.total_dl_harq_retx, snapshot.total_ul_harq_retx);
        draw_kpi_card("HARQ ReTX DL/UL", mixed_card, "Реальные события повторной передачи за интервал метрик.", card_width);
        ImGui::SameLine();

        if (snapshot.avg_rsrp_dbm != 0.0f) {
          snprintf(mixed_card, sizeof(mixed_card), "%.1f dBm / %.1f dB", snapshot.avg_rsrp_dbm, snapshot.avg_rsrq_db);
        } else {
          snprintf(mixed_card, sizeof(mixed_card), "N/A");
        }
        draw_kpi_card("RSRP / RSRQ",
                      mixed_card,
                      "Значения serving cell из MeasurementReport от реального UE.",
                      card_width);

        ImGui::Spacing();
        if (snapshot.history_size > 0) {
          ImGui::Columns(2, nullptr, false);
          ImGui::Text("История трафика");
          const float traffic_plot_width = ImGui::GetContentRegionAvail().x;
          const float dl_max             = std::max(
              1.0f, *std::max_element(snapshot.dl_history.begin(), snapshot.dl_history.begin() + snapshot.history_size) + 1.0f);
          const float ul_max             = std::max(
              1.0f, *std::max_element(snapshot.ul_history.begin(), snapshot.ul_history.begin() + snapshot.history_size) + 1.0f);
          draw_history_plot("DL Mbps",
                            "DL",
                            snapshot.dl_history.data(),
                            snapshot.history_size,
                            0.0f,
                            dl_max,
                            ImVec2(traffic_plot_width, 130.0f),
                            " Mbps",
                            1);
          draw_history_plot("UL Mbps",
                            "UL",
                            snapshot.ul_history.data(),
                            snapshot.history_size,
                            0.0f,
                            ul_max,
                            ImVec2(traffic_plot_width, 130.0f),
                            " Mbps",
                            1);
          ImGui::NextColumn();
          ImGui::Text("История качества канала");
          const float quality_plot_width = ImGui::GetContentRegionAvail().x;
          const float latency_max        = std::max(1.0f,
                                             *std::max_element(snapshot.latency_history.begin(),
                                                               snapshot.latency_history.begin() + snapshot.history_size) +
                                                 1.0f);
          const float bler_max           = std::max(
              5.0f, *std::max_element(snapshot.bler_history.begin(), snapshot.bler_history.begin() + snapshot.history_size) + 5.0f);
          const float retx_max           = std::max(
              1.0f, *std::max_element(snapshot.retx_history.begin(), snapshot.retx_history.begin() + snapshot.history_size) + 1.0f);
          draw_history_plot("Latency ms",
                            "Задержка",
                            snapshot.latency_history.data(),
                            snapshot.history_size,
                            0.0f,
                            latency_max,
                            ImVec2(quality_plot_width, 130.0f),
                            " ms",
                            1);
          draw_history_plot("BLER",
                            "BLER",
                            snapshot.bler_history.data(),
                            snapshot.history_size,
                            0.0f,
                            bler_max,
                            ImVec2(quality_plot_width, 60.0f),
                            " %",
                            1);
          draw_history_plot("HARQ ReTX",
                            "ReTX",
                            snapshot.retx_history.data(),
                            snapshot.history_size,
                            0.0f,
                            retx_max,
                            ImVec2(quality_plot_width, 60.0f),
                            "",
                            0);
          draw_history_plot("CQI",
                            "CQI",
                            snapshot.cqi_history.data(),
                            snapshot.history_size,
                            0.0f,
                            15.0f,
                            ImVec2(quality_plot_width, 60.0f),
                            "",
                            0);
          ImGui::Columns(1);
        } else {
          ImGui::TextUnformatted("Ожидание метрик...");
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("Ресурсы и радиометрики по каждому UE");

        if (ImGui::BeginTable("ue_table",
                              16,
                              ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY |
                                  ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingStretchProp,
                              ImVec2(0.0f, 240.0f))) {
          ImGui::TableSetupScrollFreeze(0, 1);
          ImGui::TableSetupColumn("RNTI");
          ImGui::TableSetupColumn("Состояние");
          ImGui::TableSetupColumn("CQI");
          ImGui::TableSetupColumn("RSRP");
          ImGui::TableSetupColumn("RSRQ");
          ImGui::TableSetupColumn("DL Mbps");
          ImGui::TableSetupColumn("UL Mbps");
          ImGui::TableSetupColumn("DL BLER");
          ImGui::TableSetupColumn("UL BLER");
          ImGui::TableSetupColumn("DL задержка");
          ImGui::TableSetupColumn("UL задержка");
          ImGui::TableSetupColumn("UL SINR");
          ImGui::TableSetupColumn("DL буфер");
          ImGui::TableSetupColumn("UL буфер");
          ImGui::TableSetupColumn("DL ReTX");
          ImGui::TableSetupColumn("UL ReTX");
          ImGui::TableHeadersRow();

          for (const auto& ue : snapshot.ues) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            const bool is_selected = snapshot.selected_rnti == ue.rnti;
            char       rnti_label[16];
            snprintf(rnti_label, sizeof(rnti_label), "0x%04x", ue.rnti);
            if (ImGui::Selectable(rnti_label, is_selected, ImGuiSelectableFlags_SpanAllColumns)) {
              std::lock_guard<std::mutex> lock(mutex);
              state.selected_rnti = ue.rnti;
            }
            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted(to_rrc_state_label(ue.rrc_state));
            ImGui::TableSetColumnIndex(2);
            if (ue.dl_cqi > 0.0f) {
              ImGui::Text("%.1f", ue.dl_cqi);
            } else {
              ImGui::TextDisabled("N/A");
            }
            ImGui::TableSetColumnIndex(3);
            if (ue.rsrp_valid) {
              ImGui::Text("%.1f dBm", ue.rsrp_dbm);
            } else {
              ImGui::TextDisabled("N/A");
            }
            ImGui::TableSetColumnIndex(4);
            if (ue.rsrq_valid) {
              ImGui::Text("%.1f dB", ue.rsrq_db);
            } else {
              ImGui::TextDisabled("N/A");
            }
            ImGui::TableSetColumnIndex(5);
            ImGui::Text("%.2f", ue.dl_mbps);
            ImGui::TableSetColumnIndex(6);
            ImGui::Text("%.2f", ue.ul_mbps);
            ImGui::TableSetColumnIndex(7);
            ImGui::Text("%.1f%%", ue.dl_bler);
            ImGui::TableSetColumnIndex(8);
            ImGui::Text("%.1f%%", ue.ul_bler);
            ImGui::TableSetColumnIndex(9);
            ImGui::Text("%.1f ms", ue.dl_latency_ms);
            ImGui::TableSetColumnIndex(10);
            ImGui::Text("%.1f ms", ue.ul_latency_ms);
            ImGui::TableSetColumnIndex(11);
            if (std::isfinite(ue.ul_sinr)) {
              ImGui::Text("%.1f dB", ue.ul_sinr);
            } else {
              ImGui::TextDisabled("N/A");
            }
            ImGui::TableSetColumnIndex(12);
            ImGui::Text("%u", ue.dl_buffer_bytes);
            ImGui::TableSetColumnIndex(13);
            ImGui::Text("%u", ue.ul_buffer_bytes);
            ImGui::TableSetColumnIndex(14);
            ImGui::Text("%.0f", ue.dl_harq_retx);
            ImGui::TableSetColumnIndex(15);
            ImGui::Text("%.0f", ue.ul_harq_retx);
          }
          ImGui::EndTable();
        }

        ImGui::TextDisabled("HARQ ReTX показывает реальные события повторной передачи, посчитанные в LTE MAC scheduler.");
        ImGui::EndTabItem();
      }

      if (ImGui::BeginTabItem("Монитор абонентов")) {
        draw_ue_monitor_tab(snapshot);
        ImGui::EndTabItem();
      }

      ImGui::EndTabBar();
    }

    ImGui::End();

    ImGui::Render();
    SDL_SetRenderDrawColor(renderer, 10, 13, 19, 255);
    SDL_RenderClear(renderer);
    ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), renderer);
    SDL_RenderPresent(renderer);
    std::this_thread::sleep_for(std::chrono::milliseconds(16));
  }

  ImGui_ImplSDLRenderer2_Shutdown();
  ImGui_ImplSDL2_Shutdown();
  ImGui::DestroyContext();
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
}

} // namespace srsenb
