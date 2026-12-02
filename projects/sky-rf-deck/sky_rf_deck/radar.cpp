#include "radar.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "cJSON.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "freertos/task.h"

static const char* TAG = "radar";

namespace {
struct CityPreset {
    const char* name;
    float lat;
    float lon;
};

constexpr CityPreset kCities[] = {
    {"AUTO", 31.2304f, 121.4737f},
    {"Shanghai", 31.2304f, 121.4737f},
    {"Shenzhen/HK", 22.5431f, 114.0579f},
    {"Beijing", 39.9042f, 116.4074f},
    {"Tokyo", 35.6762f, 139.6503f},
    {"San Francisco", 37.7749f, -122.4194f},
    {"London", 51.5074f, -0.1278f},
};
constexpr int kNumCities = sizeof(kCities) / sizeof(kCities[0]);
constexpr float kRangesKm[] = {30.0f, 60.0f, 120.0f, 220.0f};
constexpr int kNumRanges = sizeof(kRangesKm) / sizeof(kRangesKm[0]);

constexpr float kPi = 3.14159265f;

// Keep TLS handshakes and JSON parsing off core 0, where app_main (the UI loop)
// is pinned; otherwise this higher-priority task starves the radar animation.
constexpr BaseType_t kRadarTaskCore = 1;
// Skip a source that explicitly refuses us instead of paying a TLS handshake
// for the same refusal on every refresh.
constexpr uint32_t kFr24BackoffMinMs = 5 * 60 * 1000;
constexpr uint32_t kFr24BackoffMaxMs = 60 * 60 * 1000;

uint32_t nowMs() {
    return static_cast<uint32_t>(esp_timer_get_time() / 1000);
}

void computeDistBearing(float lat1, float lon1, float lat2, float lon2,
                        float& dist_km, float& bearing_deg) {
    float r1 = lat1 * kPi / 180.0f;
    float r2 = lat2 * kPi / 180.0f;
    float dlat = (lat2 - lat1) * kPi / 180.0f;
    float dlon = (lon2 - lon1) * kPi / 180.0f;

    float a = std::sin(dlat * 0.5f) * std::sin(dlat * 0.5f) +
              std::cos(r1) * std::cos(r2) * std::sin(dlon * 0.5f) * std::sin(dlon * 0.5f);
    float c = 2.0f * std::atan2(std::sqrt(a), std::sqrt(1.0f - a));
    dist_km = 6371.0f * c;

    float y = std::sin(dlon) * std::cos(r2);
    float x = std::cos(r1) * std::sin(r2) - std::sin(r1) * std::cos(r2) * std::cos(dlon);
    float b = std::atan2(y, x) * 180.0f / kPi;
    if (b < 0.0f) b += 360.0f;
    bearing_deg = b;
}

bool wifiHasIp() {
    esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (!netif) netif = esp_netif_get_default_netif();
    if (!netif) return false;
    esp_netif_ip_info_t ip = {};
    return (esp_netif_get_ip_info(netif, &ip) == ESP_OK && ip.ip.addr != 0);
}

void copyStr(char* dst, size_t dst_sz, const char* src) {
    if (!dst || dst_sz == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    std::strncpy(dst, src, dst_sz - 1);
    dst[dst_sz - 1] = '\0';
}

// Parse one FR24 JSON array `[...]` into an Aircraft struct without cJSON DOM overhead.
bool parseFr24Array(const char* arr, float c_lat, float c_lon, float range_km,
                    char fields[18][20], Aircraft& ac) {
    // Fields: 0:hex, 1:lat, 2:lon, 3:track, 4:alt, 5:spd, 6:squawk, 7:radar,
    // 8:type, 9:reg, 10:ts, 11:orig, 12:dest, 13:flight, 14:on_gnd, 15:vspeed, 16:callsign
    std::memset(fields, 0, 18 * 20);
    int fi = 0;
    const char* p = arr;
    if (*p == '[') p++;
    while (*p && *p != ']' && fi < 18) {
        while (*p == ' ' || *p == '\t') p++;
        int out_i = 0;
        if (*p == '"') {
            p++;
            while (*p && *p != '"') {
                if (*p == '\\' && *(p + 1)) p++;
                if (out_i < 19) fields[fi][out_i++] = *p;
                p++;
            }
            if (*p == '"') p++;
        } else {
            while (*p && *p != ',' && *p != ']') {
                if (out_i < 19 && *p != ' ') fields[fi][out_i++] = *p;
                p++;
            }
        }
        fields[fi][out_i] = '\0';
        fi++;
        while (*p && *p != ',' && *p != ']') p++;
        if (*p == ',') p++;
    }
    if (fi < 17) return false;

    float lat = std::strtof(fields[1], nullptr);
    float lon = std::strtof(fields[2], nullptr);
    if (lat == 0.0f && lon == 0.0f) return false;

    float dist = 0.0f, brg = 0.0f;
    computeDistBearing(c_lat, c_lon, lat, lon, dist, brg);
    if (dist > range_km * 1.15f) return false;

    ac = {};
    ac.lat = lat;
    ac.lon = lon;
    ac.dist_km = dist;
    ac.bearing_deg = brg;
    ac.heading_deg = static_cast<int16_t>(std::atoi(fields[3]));
    ac.alt_ft = std::atoi(fields[4]);
    ac.speed_kt = static_cast<int16_t>(std::atoi(fields[5]));
    ac.vspeed_fpm = static_cast<int16_t>(std::atoi(fields[15]));
    copyStr(ac.type, sizeof(ac.type), fields[8]);
    copyStr(ac.reg, sizeof(ac.reg), fields[9]);
    copyStr(ac.origin, sizeof(ac.origin), fields[11]);
    copyStr(ac.dest, sizeof(ac.dest), fields[12]);
    copyStr(ac.flight, sizeof(ac.flight), fields[13]);
    copyStr(ac.callsign, sizeof(ac.callsign),
            fields[16][0] ? fields[16] : (fields[13][0] ? fields[13] : fields[9]));
    if (!ac.callsign[0]) copyStr(ac.callsign, sizeof(ac.callsign), fields[0]);
    return true;
}

void insertNearest(Aircraft* list, int& count, int max_n, const Aircraft& ac) {
    int pos = count;
    for (int i = 0; i < count; ++i) {
        if (ac.dist_km < list[i].dist_km) {
            pos = i;
            break;
        }
    }
    if (pos >= max_n) return;
    int limit = (count < max_n) ? count : (max_n - 1);
    for (int i = limit; i > pos; --i) {
        list[i] = list[i - 1];
    }
    list[pos] = ac;
    if (count < max_n) count++;
}
}  // namespace

void SkyRadar::start() {
    mu_ = xSemaphoreCreateMutex();
    snap_.range_km = kRangesKm[range_idx_];
    xTaskCreatePinnedToCore(taskEntry, "sky_radar", 10240, this, 3, nullptr, kRadarTaskCore);
}

void SkyRadar::getSnapshot(RadarSnapshot& out) {
    if (mu_ && xSemaphoreTake(mu_, 0) == pdTRUE) {
        out = snap_;
        xSemaphoreGive(mu_);
    }
}

void SkyRadar::nextCity() {
    if (mu_ && xSemaphoreTake(mu_, pdMS_TO_TICKS(50)) == pdTRUE) {
        city_idx_ = (city_idx_ + 1) % kNumCities;
        if (city_idx_ == 0) {
            snap_.center_lat = auto_lat_;
            snap_.center_lon = auto_lon_;
            copyStr(snap_.city, sizeof(snap_.city), auto_city_);
        } else {
            snap_.center_lat = kCities[city_idx_].lat;
            snap_.center_lon = kCities[city_idx_].lon;
            copyStr(snap_.city, sizeof(snap_.city), kCities[city_idx_].name);
        }
        snap_.count = 0;
        std::snprintf(snap_.status, sizeof(snap_.status), "Scan %.14s...", snap_.city);
        xSemaphoreGive(mu_);
    }
    refresh_now_ = true;
}

void SkyRadar::setCustomLocation(float lat, float lon, const char* name) {
    if (mu_ && xSemaphoreTake(mu_, pdMS_TO_TICKS(50)) == pdTRUE) {
        snap_.center_lat = lat;
        snap_.center_lon = lon;
        std::snprintf(snap_.city, sizeof(snap_.city), "%s", name ? name : "Custom");
        snap_.count = 0;
        xSemaphoreGive(mu_);
    }
    refresh_now_ = true;
}

void SkyRadar::cycleRange(int delta) {
    if (mu_ && xSemaphoreTake(mu_, pdMS_TO_TICKS(50)) == pdTRUE) {
        range_idx_ += delta;
        if (range_idx_ < 0) range_idx_ = 0;
        if (range_idx_ >= kNumRanges) range_idx_ = kNumRanges - 1;
        snap_.range_km = kRangesKm[range_idx_];
        xSemaphoreGive(mu_);
    }
    refresh_now_ = true;
}

void SkyRadar::requestRefreshNow() {
    refresh_now_ = true;
}

void SkyRadar::setPaused(bool paused) {
    paused_ = paused;
}

void SkyRadar::taskEntry(void* arg) {
    static_cast<SkyRadar*>(arg)->taskLoop();
}

bool SkyRadar::detectIpLocation() {
    esp_http_client_config_t cfg = {};
    cfg.url = "http://ip-api.com/json/?fields=status,city,lat,lon";
    cfg.timeout_ms = 5000;
    cfg.buffer_size = 1024;

    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client) return false;

    char buf[512] = {};
    int total = 0;
    bool ok = false;
    if (esp_http_client_open(client, 0) == ESP_OK) {
        esp_http_client_fetch_headers(client);
        int status = esp_http_client_get_status_code(client);
        if (status == 200) {
            int r = 0;
            while (total < static_cast<int>(sizeof(buf) - 1) &&
                   (r = esp_http_client_read(client, buf + total, sizeof(buf) - 1 - total)) > 0) {
                total += r;
            }
            buf[total] = '\0';
            cJSON* root = cJSON_Parse(buf);
            if (root) {
                cJSON* st = cJSON_GetObjectItem(root, "status");
                cJSON* lat = cJSON_GetObjectItem(root, "lat");
                cJSON* lon = cJSON_GetObjectItem(root, "lon");
                cJSON* city = cJSON_GetObjectItem(root, "city");
                if (cJSON_IsString(st) && std::strcmp(st->valuestring, "success") == 0 &&
                    cJSON_IsNumber(lat) && cJSON_IsNumber(lon)) {
                    auto_lat_ = static_cast<float>(lat->valuedouble);
                    auto_lon_ = static_cast<float>(lon->valuedouble);
                    if (cJSON_IsString(city) && city->valuestring[0]) {
                        std::snprintf(auto_city_, sizeof(auto_city_), "%s", city->valuestring);
                    }
                    ok = true;
                    ESP_LOGI(TAG, "Auto-located via IP: %s (%.3f, %.3f)",
                             auto_city_, auto_lat_, auto_lon_);
                }
                cJSON_Delete(root);
            }
        }
        esp_http_client_close(client);
    }
    esp_http_client_cleanup(client);
    return ok;
}

SkyRadar::FetchResult SkyRadar::fetchFr24(float lat, float lon, float range_km) {
    float dlat = range_km / 111.0f;
    float cos_lat = std::cos(lat * kPi / 180.0f);
    if (cos_lat < 0.2f) cos_lat = 0.2f;
    float dlon = range_km / (111.0f * cos_lat);

    std::snprintf(scratch_url_, sizeof(scratch_url_),
                  "https://data-cloud.flightradar24.com/zones/fcgi/feed.js"
                  "?bounds=%.3f,%.3f,%.3f,%.3f&faa=1&satellite=1&mlat=1&flarm=1"
                  "&adsb=1&gnd=0&air=1&vehicles=0&estimated=0&maxage=14400&gliders=0&stats=0",
                  lat + dlat, lat - dlat, lon - dlon, lon + dlon);

    esp_http_client_config_t cfg = {};
    cfg.url = scratch_url_;
    cfg.timeout_ms = 8000;
    cfg.buffer_size = 2048;
    cfg.buffer_size_tx = 768;
    cfg.user_agent = "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/126.0.0.0 Safari/537.36";
    cfg.crt_bundle_attach = esp_crt_bundle_attach;

    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client) return FetchResult::kFailed;
    esp_http_client_set_header(client, "Accept", "application/json");
    esp_http_client_set_header(client, "Origin", "https://www.flightradar24.com");
    esp_http_client_set_header(client, "Referer", "https://www.flightradar24.com/");

    int found_count = 0;
    bool http_ok = false;
    bool refused = false;

    if (esp_http_client_open(client, 0) == ESP_OK) {
        esp_http_client_fetch_headers(client);
        int code = esp_http_client_get_status_code(client);
        refused = (code == 401 || code == 403 || code == 429);
        if (code == 200) {
            http_ok = true;
            // Stream-parse [...] arrays directly using member scratch buffers
            int arr_pos = 0;
            bool in_arr = false;
            bool in_str = false;
            bool esc = false;
            int bytes_read = 0;
            int total_bytes = 0;

            while (total_bytes < 65536 &&
                   (bytes_read = esp_http_client_read(client, scratch_chunk_, sizeof(scratch_chunk_))) > 0) {
                total_bytes += bytes_read;
                for (int i = 0; i < bytes_read; ++i) {
                    char ch = scratch_chunk_[i];
                    if (!in_arr) {
                        if (ch == '[') {
                            in_arr = true;
                            in_str = false;
                            esc = false;
                            arr_pos = 0;
                            scratch_arr_[arr_pos++] = '[';
                        }
                    } else {
                        if (arr_pos < static_cast<int>(sizeof(scratch_arr_) - 2)) {
                            scratch_arr_[arr_pos++] = ch;
                        }
                        if (esc) {
                            esc = false;
                        } else if (in_str) {
                            if (ch == '\\') esc = true;
                            else if (ch == '"') in_str = false;
                        } else {
                            if (ch == '"') {
                                in_str = true;
                            } else if (ch == ']') {
                                scratch_arr_[arr_pos] = '\0';
                                Aircraft ac;
                                if (parseFr24Array(scratch_arr_, lat, lon, range_km, scratch_fields_, ac)) {
                                    insertNearest(scratch_found_, found_count, RadarSnapshot::kMaxAircraft, ac);
                                }
                                in_arr = false;
                            }
                        }
                    }
                }
            }
            ESP_LOGI(TAG, "FR24 ok (%d bytes) -> %d aircraft in %.0f km (stack HWM=%u)",
                     total_bytes, found_count, range_km,
                     (unsigned)uxTaskGetStackHighWaterMark(nullptr));
        } else {
            ESP_LOGW(TAG, "FR24 HTTP %d", code);
        }
        esp_http_client_close(client);
    } else {
        ESP_LOGW(TAG, "FR24 connect failed");
    }
    esp_http_client_cleanup(client);

    if (http_ok && found_count > 0) {
        if (xSemaphoreTake(mu_, pdMS_TO_TICKS(100)) == pdTRUE) {
            std::memcpy(snap_.list, scratch_found_, sizeof(Aircraft) * found_count);
            snap_.count = found_count;
            std::snprintf(snap_.source, sizeof(snap_.source), "FR24");
            std::snprintf(snap_.status, sizeof(snap_.status), "%d LIVE", found_count);
            snap_.last_update_ms = nowMs();
            xSemaphoreGive(mu_);
        }
        return FetchResult::kOk;
    }
    return refused ? FetchResult::kRefused : FetchResult::kFailed;
}

bool SkyRadar::fetchAdsbLol(float lat, float lon, float range_km) {
    int dist_nm = static_cast<int>(range_km / 1.852f + 0.5f);
    if (dist_nm < 15) dist_nm = 15;
    if (dist_nm > 250) dist_nm = 250;

    std::snprintf(scratch_url_, sizeof(scratch_url_), "https://api.adsb.lol/v2/lat/%.3f/lon/%.3f/dist/%d",
                  lat, lon, dist_nm);

    esp_http_client_config_t cfg = {};
    cfg.url = scratch_url_;
    cfg.timeout_ms = 8000;
    cfg.buffer_size = 2048;
    cfg.crt_bundle_attach = esp_crt_bundle_attach;

    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client) return false;

    char* buf = static_cast<char*>(std::malloc(20480));
    if (!buf) {
        esp_http_client_cleanup(client);
        return false;
    }

    int total = 0;
    bool ok = false;
    int found_count = 0;

    if (esp_http_client_open(client, 0) == ESP_OK) {
        esp_http_client_fetch_headers(client);
        if (esp_http_client_get_status_code(client) == 200) {
            int r = 0;
            while (total < 20479 &&
                   (r = esp_http_client_read(client, buf + total, 20479 - total)) > 0) {
                total += r;
            }
            buf[total] = '\0';
            cJSON* root = cJSON_Parse(buf);
            if (root) {
                cJSON* ac_arr = cJSON_GetObjectItem(root, "ac");
                if (cJSON_IsArray(ac_arr)) {
                    ok = true;
                    cJSON* item = nullptr;
                    cJSON_ArrayForEach(item, ac_arr) {
                        cJSON* jlat = cJSON_GetObjectItem(item, "lat");
                        cJSON* jlon = cJSON_GetObjectItem(item, "lon");
                        if (!cJSON_IsNumber(jlat) || !cJSON_IsNumber(jlon)) continue;
                        Aircraft ac = {};
                        ac.lat = static_cast<float>(jlat->valuedouble);
                        ac.lon = static_cast<float>(jlon->valuedouble);
                        computeDistBearing(lat, lon, ac.lat, ac.lon, ac.dist_km, ac.bearing_deg);
                        if (ac.dist_km > range_km * 1.15f) continue;

                        cJSON* fl = cJSON_GetObjectItem(item, "flight");
                        cJSON* tp = cJSON_GetObjectItem(item, "t");
                        cJSON* rg = cJSON_GetObjectItem(item, "r");
                        cJSON* al = cJSON_GetObjectItem(item, "alt_baro");
                        cJSON* gs = cJSON_GetObjectItem(item, "gs");
                        cJSON* tr = cJSON_GetObjectItem(item, "track");
                        cJSON* vr = cJSON_GetObjectItem(item, "baro_rate");

                        if (cJSON_IsString(fl)) {
                            copyStr(ac.callsign, sizeof(ac.callsign), fl->valuestring);
                            for (int k = std::strlen(ac.callsign) - 1; k >= 0 && ac.callsign[k] == ' '; --k) {
                                ac.callsign[k] = '\0';
                            }
                        }
                        if (!ac.callsign[0] && cJSON_IsString(rg)) {
                            copyStr(ac.callsign, sizeof(ac.callsign), rg->valuestring);
                        }
                        if (cJSON_IsString(tp)) copyStr(ac.type, sizeof(ac.type), tp->valuestring);
                        if (cJSON_IsString(rg)) copyStr(ac.reg, sizeof(ac.reg), rg->valuestring);
                        if (cJSON_IsNumber(al)) ac.alt_ft = al->valueint;
                        if (cJSON_IsNumber(gs)) ac.speed_kt = static_cast<int16_t>(gs->valuedouble);
                        if (cJSON_IsNumber(tr)) ac.heading_deg = static_cast<int16_t>(tr->valuedouble);
                        if (cJSON_IsNumber(vr)) ac.vspeed_fpm = static_cast<int16_t>(vr->valueint);

                        insertNearest(scratch_found_, found_count, RadarSnapshot::kMaxAircraft, ac);
                    }
                }
                cJSON_Delete(root);
            }
        }
        esp_http_client_close(client);
    }

    std::free(buf);
    esp_http_client_cleanup(client);

    if (ok) {
        if (xSemaphoreTake(mu_, pdMS_TO_TICKS(100)) == pdTRUE) {
            std::memcpy(snap_.list, scratch_found_, sizeof(Aircraft) * found_count);
            snap_.count = found_count;
            std::snprintf(snap_.source, sizeof(snap_.source), "ADSB.LOL");
            std::snprintf(snap_.status, sizeof(snap_.status),
                          found_count > 0 ? "%d LIVE" : "0 IN RANGE", found_count);
            snap_.last_update_ms = nowMs();
            xSemaphoreGive(mu_);
        }
    }
    return ok;
}

void SkyRadar::taskLoop() {
    uint32_t last_fetch_ms = 0;

    while (true) {
        if (paused_) {
            vTaskDelay(pdMS_TO_TICKS(250));
            continue;
        }

        if (!wifiHasIp()) {
            if (xSemaphoreTake(mu_, pdMS_TO_TICKS(50)) == pdTRUE) {
                std::snprintf(snap_.status, sizeof(snap_.status), "Waiting Wi-Fi...");
                xSemaphoreGive(mu_);
            }
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }

        if (!auto_loc_done_) {
            if (xSemaphoreTake(mu_, pdMS_TO_TICKS(50)) == pdTRUE) {
                std::snprintf(snap_.status, sizeof(snap_.status), "Locating IP...");
                xSemaphoreGive(mu_);
            }
            if (detectIpLocation()) {
                if (xSemaphoreTake(mu_, pdMS_TO_TICKS(50)) == pdTRUE) {
                    if (city_idx_ == 0) {
                        snap_.center_lat = auto_lat_;
                        snap_.center_lon = auto_lon_;
                        std::snprintf(snap_.city, sizeof(snap_.city), "%s", auto_city_);
                    }
                    xSemaphoreGive(mu_);
                }
            }
            auto_loc_done_ = true;
            refresh_now_ = true;
        }

        uint32_t now_ms = nowMs();
        if (refresh_now_ || (now_ms - last_fetch_ms >= 10000)) {
            refresh_now_ = false;
            float lat = 0.0f, lon = 0.0f, rng = 100.0f;
            if (xSemaphoreTake(mu_, pdMS_TO_TICKS(50)) == pdTRUE) {
                snap_.fetching = true;
                lat = snap_.center_lat;
                lon = snap_.center_lon;
                rng = snap_.range_km;
                xSemaphoreGive(mu_);
            }

            bool ok = false;
            bool fr24_backing_off = fr24_backoff_ms_ != 0 &&
                                    static_cast<int32_t>(nowMs() - fr24_retry_at_ms_) < 0;
            if (!fr24_backing_off) {
                FetchResult fr = fetchFr24(lat, lon, rng);
                if (fr == FetchResult::kOk) {
                    ok = true;
                    fr24_backoff_ms_ = 0;
                } else if (fr == FetchResult::kRefused) {
                    fr24_backoff_ms_ = fr24_backoff_ms_ == 0
                                           ? kFr24BackoffMinMs
                                           : std::min(fr24_backoff_ms_ * 2, kFr24BackoffMaxMs);
                    fr24_retry_at_ms_ = nowMs() + fr24_backoff_ms_;
                    ESP_LOGW(TAG, "FR24 refused, using adsb.lol only for %lu s",
                             static_cast<unsigned long>(fr24_backoff_ms_ / 1000));
                }
            }
            if (!ok) {
                ok = fetchAdsbLol(lat, lon, rng);
            }
            if (!ok) {
                if (xSemaphoreTake(mu_, pdMS_TO_TICKS(50)) == pdTRUE) {
                    std::snprintf(snap_.status, sizeof(snap_.status), "Net retry...");
                    xSemaphoreGive(mu_);
                }
            }

            if (xSemaphoreTake(mu_, pdMS_TO_TICKS(50)) == pdTRUE) {
                snap_.fetching = false;
                xSemaphoreGive(mu_);
            }
            last_fetch_ms = nowMs();
        }

        vTaskDelay(pdMS_TO_TICKS(200));
    }
}
