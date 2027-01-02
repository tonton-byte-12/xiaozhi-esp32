#pragma once

#include "esp_http_server.h"
#include <functional>
#include <string>

struct BunnyPortalConfig {
    std::string ota_url;
    std::string ws_url;
    std::string token;
    bool auto_listen = true;
};

using BunnyChatHandler = std::function<std::string(const std::string& message)>;
using BunnyCmdHandler = std::function<void(const std::string& cmd, const std::string& value)>;
using BunnyOtaCheckHandler = std::function<std::string()>;

BunnyPortalConfig LoadBunnyPortalConfig();
void SaveBunnyPortalConfig(const BunnyPortalConfig& cfg);

void RegisterBunnyPortalEndpoints(
    httpd_handle_t server,
    BunnyChatHandler on_chat,
    BunnyCmdHandler on_cmd,
    BunnyOtaCheckHandler on_ota_check);
