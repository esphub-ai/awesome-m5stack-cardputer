// SPDX-License-Identifier: MIT
// Host preview renderer: drives upstream's unmodified src/ui/terminal_ui.cpp
// (with src/core) through M5GFX's in-memory sprite engine and writes 3x PNGs.
// The models are illustrative sample data; no hardware, radio or GNSS runs.
#include "M5Cardputer.h"

#include "cmt/core/channel_plan.h"
#include "cmt/core/geo.h"
#include "cmt/platform/terminal_ui.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

PreviewCardputer M5Cardputer;
PreviewSerial Serial;

namespace cmt {
// Defined with Arduino/TinyGPSPlus code in upstream gnss_service.cpp; only the
// no-teammate home screen uses it, which these previews never render.
const char* gnssLinkLabel(GnssLink) { std::abort(); }
}  // namespace cmt

namespace {

constexpr int kWidth = 240;
constexpr int kHeight = 135;
constexpr int kScale = 3;

void writePng(const std::string& path) {
  lgfx::LGFX_Sprite big;
  big.setColorDepth(24);
  if (!big.createSprite(kWidth * kScale, kHeight * kScale)) std::abort();
  for (int y = 0; y < kHeight; ++y) {
    for (int x = 0; x < kWidth; ++x) {
      const auto rgb = M5Cardputer.Display.readPixelRGB(x, y);
      big.fillRect(x * kScale, y * kScale, kScale, kScale,
                   lgfx::color888(rgb.R8(), rgb.G8(), rgb.B8()));
    }
  }
  std::size_t length = 0;
  void* png = big.createPng(&length, 0, 0, big.width(), big.height());
  if (png == nullptr) std::abort();
  FILE* file = std::fopen(path.c_str(), "wb");
  if (file == nullptr || std::fwrite(png, 1, length, file) != length) std::abort();
  std::fclose(file);
  free(png);
  std::printf("%s %zu bytes\n", path.c_str(), length);
}

cmt::GeoPoint point(double lat, double lon, int alt) {
  cmt::GeoPoint value{};
  value.latitude = lat;
  value.longitude = lon;
  value.altitude_m = static_cast<std::int16_t>(alt);
  value.valid = true;
  return value;
}

cmt::UiPeer peer(const char* callsign, const cmt::GeoPoint& own, const cmt::GeoPoint* where,
                 std::uint32_t age, std::uint32_t position_age, float rssi, std::uint8_t battery) {
  cmt::UiPeer value{};
  value.callsign = callsign;
  value.age_seconds = age;
  value.position_age_seconds = position_age;
  value.rssi_dbm = rssi;
  value.battery_percent = battery;
  value.has_position = where != nullptr;
  if (where != nullptr) value.relative = cmt::relativePosition(own, *where, 6, 8);
  return value;
}

}  // namespace

int main(int argc, char** argv) {
  const std::string out = argc > 1 ? argv[1] : ".";
  M5Cardputer.Display.setColorDepth(16);
  if (!M5Cardputer.Display.createSprite(kWidth, kHeight)) return 1;

  cmt::TerminalUi ui;
  ui.begin();
  if (!ui.enableFrameBuffer()) return 1;

  cmt::GroupProfile group{};
  if (!cmt::deriveGroupProfile("2468", group)) return 1;

  // Home: GNSS fix, three teammates (two placed on the radar, one without a fix).
  const cmt::GeoPoint own = point(24.13720, 121.27100, 3150);
  const cmt::GeoPoint ben = point(24.13850, 121.27250, 3180);
  const cmt::GeoPoint cindy = point(24.13410, 121.26820, 3090);
  cmt::UiHomeModel home{};
  home.callsign = "ALEX";
  home.group_id = group.group_id;
  home.frequency_mhz = group.frequency_mhz;
  home.battery_percent = 82;
  home.radio_ready = true;
  home.sd_ready = true;
  home.voice_ready = true;
  home.volume_percent = 70;
  home.satellites = 9;
  home.satellites_in_view = 14;
  home.gnss_link = cmt::GnssLink::Fixed;
  home.own_position = own;
  home.own_accuracy_m = 6;
  home.peers.push_back(peer("BEN", own, &ben, 40, 40, -92.0F, 76));
  home.peers.push_back(peer("CINDY", own, &cindy, 95, 95, -104.0F, 64));
  home.peers.push_back(peer("DAVE", own, nullptr, 20, 0, -88.0F, 90));
  home.selected_peer = 0;
  home.tx_inhibited = false;
  ui.renderHome(home);
  writePng(out + "/cover.png");

  // Incoming push-to-talk voice clip, waiting for Enter.
  cmt::UiInboxItem voice{};
  voice.sender = "BEN";
  voice.label = "1202-0042";
  voice.rssi_dbm = -92.0F;
  voice.is_voice = true;
  voice.clip_available = true;
  voice.index = 0;
  voice.total = 2;
  ui.renderInbox(voice);
  writePng(out + "/screen2.png");

  // Canned-message menu with upstream's built-in phrases.
  const std::vector<std::string> phrases = {
      "一切平安", "我們在休息用餐", "已登頂", "返回中", "處理狀況中", "請求支援 / 原地等待"};
  ui.renderMessageMenu(phrases, 2);
  writePng(out + "/screen3.png");

  // Find mode: RSSI trend towards a teammate without coordinates.
  cmt::UiRangingModel ranging{};
  ranging.callsign = "DAVE";
  ranging.has_sample = true;
  ranging.rssi_dbm = -84.0F;
  ranging.sample_age_seconds = 2;
  ranging.trend = 1;
  ranging.remaining_seconds = 38;
  ranging.history = {-103, -101, -102, -99, -98, -99, -96, -95, -96, -93,
                     -92, -93, -90, -89, -90, -87, -86, -87, -85, -84};
  ui.renderRanging(ranging);
  writePng(out + "/screen4.png");

  // Antenna safety check shown after pairing; transmit stays off until Y.
  ui.renderAntennaCheck(true);
  writePng(out + "/screen5.png");
  return 0;
}
