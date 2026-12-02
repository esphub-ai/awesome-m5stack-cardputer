#pragma once

#include <cstdint>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

struct Aircraft {
    char callsign[12] = {};
    char flight[12] = {};
    char type[8] = {};
    char reg[12] = {};
    char origin[6] = {};
    char dest[6] = {};
    float lat = 0.0f;
    float lon = 0.0f;
    float dist_km = 0.0f;
    float bearing_deg = 0.0f;
    int32_t alt_ft = 0;
    int16_t speed_kt = 0;
    int16_t heading_deg = 0;
    int16_t vspeed_fpm = 0;
};

struct RadarSnapshot {
    static constexpr int kMaxAircraft = 24;
    Aircraft list[kMaxAircraft];
    int count = 0;
    float center_lat = 31.2304f;
    float center_lon = 121.4737f;
    float range_km = 100.0f;
    char city[24] = "Shanghai";
    char source[16] = "INIT";
    char status[36] = "Connecting Wi-Fi...";
    bool fetching = false;
    uint32_t last_update_ms = 0;
};

class SkyRadar {
public:
    void start();
    // Never blocks: if the fetch task holds the lock, `out` keeps the previous frame.
    void getSnapshot(RadarSnapshot& out);

    void nextCity();
    void setCustomLocation(float lat, float lon, const char* name);
    void cycleRange(int delta);
    void requestRefreshNow();
    void setPaused(bool paused);

private:
    enum class FetchResult { kOk, kRefused, kFailed };

    static void taskEntry(void* arg);
    void taskLoop();
    bool detectIpLocation();
    FetchResult fetchFr24(float lat, float lon, float range_km);
    bool fetchAdsbLol(float lat, float lon, float range_km);

    SemaphoreHandle_t mu_ = nullptr;
    RadarSnapshot snap_;
    int city_idx_ = 0;
    int range_idx_ = 2;  // 0:25km, 1:50km, 2:100km, 3:200km
    bool auto_loc_done_ = false;
    float auto_lat_ = 31.2304f;
    float auto_lon_ = 121.4737f;
    char auto_city_[24] = "Shanghai";
    volatile bool refresh_now_ = true;
    volatile bool paused_ = false;

    // FR24 back-off after an explicit refusal (401/403/429); reset on success.
    uint32_t fr24_backoff_ms_ = 0;
    uint32_t fr24_retry_at_ms_ = 0;

    // Heap/member scratch buffers to keep sky_radar task stack tiny during TLS
    Aircraft scratch_found_[RadarSnapshot::kMaxAircraft];
    char scratch_chunk_[512];
    char scratch_arr_[320];
    char scratch_url_[280];
    char scratch_fields_[18][20];
};
