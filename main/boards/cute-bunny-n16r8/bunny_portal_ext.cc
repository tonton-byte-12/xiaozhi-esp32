#include "bunny_portal_ext.h"
#include "config.h"
#include "cJSON.h"
#include "esp_log.h"
#include "nvs.h"
#include <cstdlib>
#include <cstring>

namespace {

constexpr const char* TAG = "BunnyPortal";

std::string ReadRequestBody(httpd_req_t* req) {
    if (req->content_len <= 0) {
        return {};
    }
    std::string body(static_cast<size_t>(req->content_len), '\0');
    int received = 0;
    while (received < req->content_len) {
        int r = httpd_req_recv(req, body.data() + received, req->content_len - received);
        if (r <= 0) {
            break;
        }
        received += r;
    }
    body.resize(received > 0 ? static_cast<size_t>(received) : 0);
    return body;
}

esp_err_t SendJsonResponse(httpd_req_t* req, const std::string& json_str, int status_code = 200) {
    char status_hdr[32];
    snprintf(status_hdr, sizeof(status_hdr), "%d OK", status_code);
    httpd_resp_set_status(req, status_code == 200 ? "200 OK" : status_hdr);
    httpd_resp_set_type(req, "application/json; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, json_str.c_str(), HTTPD_RESP_USE_STRLEN);
}

struct PortalContext {
    BunnyChatHandler on_chat;
    BunnyCmdHandler on_cmd;
    BunnyOtaCheckHandler on_ota_check;
};

}  // namespace

BunnyPortalConfig LoadBunnyPortalConfig() {
    BunnyPortalConfig cfg;
    cfg.auto_listen = (CUTE_BUNNY_AUTO_LISTEN_DEFAULT != 0);

    nvs_handle_t handle;
    if (nvs_open(CUTE_BUNNY_NVS_NAMESPACE, NVS_READONLY, &handle) == ESP_OK) {
        size_t len = 0;
        char buf[384];

        if (nvs_get_str(handle, "ota_url", nullptr, &len) == ESP_OK && len > 0 && len <= sizeof(buf)) {
            if (nvs_get_str(handle, "ota_url", buf, &len) == ESP_OK) {
                cfg.ota_url = buf;
            }
        }
        len = 0;
        if (nvs_get_str(handle, "ws_url", nullptr, &len) == ESP_OK && len > 0 && len <= sizeof(buf)) {
            if (nvs_get_str(handle, "ws_url", buf, &len) == ESP_OK) {
                cfg.ws_url = buf;
            }
        }
        len = 0;
        if (nvs_get_str(handle, "token", nullptr, &len) == ESP_OK && len > 0 && len <= sizeof(buf)) {
            if (nvs_get_str(handle, "token", buf, &len) == ESP_OK) {
                cfg.token = buf;
            }
        }
        uint8_t auto_listen = cfg.auto_listen ? 1 : 0;
        if (nvs_get_u8(handle, "auto_listen", &auto_listen) == ESP_OK) {
            cfg.auto_listen = (auto_listen != 0);
        }
        nvs_close(handle);
    }
    return cfg;
}

void SaveBunnyPortalConfig(const BunnyPortalConfig& cfg) {
    nvs_handle_t handle;
    if (nvs_open(CUTE_BUNNY_NVS_NAMESPACE, NVS_READWRITE, &handle) == ESP_OK) {
        nvs_set_str(handle, "ota_url", cfg.ota_url.c_str());
        nvs_set_str(handle, "ws_url", cfg.ws_url.c_str());
        nvs_set_str(handle, "token", cfg.token.c_str());
        nvs_set_u8(handle, "auto_listen", cfg.auto_listen ? 1 : 0);
        nvs_commit(handle);
        nvs_close(handle);
    }
}

void RegisterBunnyPortalEndpoints(
    httpd_handle_t server,
    BunnyChatHandler on_chat,
    BunnyCmdHandler on_cmd,
    BunnyOtaCheckHandler on_ota_check) {

    if (server == nullptr) {
        ESP_LOGW(TAG, "HTTP server is null, skip registering portal endpoints");
        return;
    }

    auto* ctx = new PortalContext{
        std::move(on_chat),
        std::move(on_cmd),
        std::move(on_ota_check),
    };

    httpd_uri_t get_config = {
        .uri = "/api/config",
        .method = HTTP_GET,
        .handler = [](httpd_req_t* req) -> esp_err_t {
            BunnyPortalConfig cfg = LoadBunnyPortalConfig();
            cJSON* root = cJSON_CreateObject();
            cJSON_AddStringToObject(root, "ota_url", cfg.ota_url.c_str());
            cJSON_AddStringToObject(root, "ws_url", cfg.ws_url.c_str());
            cJSON_AddBoolToObject(root, "has_token", !cfg.token.empty());
            cJSON_AddBoolToObject(root, "auto_listen", cfg.auto_listen);
            char* out = cJSON_PrintUnformatted(root);
            std::string body = out ? out : "{}";
            free(out);
            cJSON_Delete(root);
            return SendJsonResponse(req, body);
        },
        .user_ctx = ctx,
    };

    httpd_uri_t post_config = {
        .uri = "/api/config",
        .method = HTTP_POST,
        .handler = [](httpd_req_t* req) -> esp_err_t {
            auto* c = static_cast<PortalContext*>(req->user_ctx);
            std::string body = ReadRequestBody(req);
            cJSON* json = cJSON_Parse(body.c_str());
            if (!json) {
                return SendJsonResponse(req, "{\"ok\":false,\"error\":\"invalid_json\"}", 400);
            }

            BunnyPortalConfig cfg = LoadBunnyPortalConfig();
            const cJSON* ota = cJSON_GetObjectItemCaseSensitive(json, "ota_url");
            const cJSON* ws = cJSON_GetObjectItemCaseSensitive(json, "ws_url");
            const cJSON* tok = cJSON_GetObjectItemCaseSensitive(json, "token");
            const cJSON* al = cJSON_GetObjectItemCaseSensitive(json, "auto_listen");

            if (cJSON_IsString(ota)) cfg.ota_url = ota->valuestring;
            if (cJSON_IsString(ws)) cfg.ws_url = ws->valuestring;
            if (cJSON_IsString(tok) && tok->valuestring[0] != '\0') cfg.token = tok->valuestring;
            if (cJSON_IsBool(al)) cfg.auto_listen = cJSON_IsTrue(al);

            cJSON_Delete(json);
            SaveBunnyPortalConfig(cfg);

            if (c && c->on_cmd) {
                c->on_cmd("config_updated", cfg.ws_url);
            }
            return SendJsonResponse(req, "{\"ok\":true}");
        },
        .user_ctx = ctx,
    };

    httpd_uri_t post_control = {
        .uri = "/api/control",
        .method = HTTP_POST,
        .handler = [](httpd_req_t* req) -> esp_err_t {
            auto* c = static_cast<PortalContext*>(req->user_ctx);
            std::string body = ReadRequestBody(req);
            cJSON* json = cJSON_Parse(body.c_str());
            if (!json) {
                return SendJsonResponse(req, "{\"ok\":false,\"error\":\"invalid_json\"}", 400);
            }

            std::string cmd;
            std::string value;
            const cJSON* jcmd = cJSON_GetObjectItemCaseSensitive(json, "cmd");
            const cJSON* jval = cJSON_GetObjectItemCaseSensitive(json, "value");
            if (cJSON_IsString(jcmd)) cmd = jcmd->valuestring;
            if (cJSON_IsString(jval)) value = jval->valuestring;
            cJSON_Delete(json);

            if (c && c->on_cmd) {
                c->on_cmd(cmd, value);
            }
            return SendJsonResponse(req, "{\"ok\":true}");
        },
        .user_ctx = ctx,
    };

    httpd_uri_t post_ota_check = {
        .uri = "/api/ota/check",
        .method = HTTP_POST,
        .handler = [](httpd_req_t* req) -> esp_err_t {
            auto* c = static_cast<PortalContext*>(req->user_ctx);
            std::string status = (c && c->on_ota_check) ? c->on_ota_check() : "no_handler";
            cJSON* root = cJSON_CreateObject();
            cJSON_AddStringToObject(root, "status", status.c_str());
            char* out = cJSON_PrintUnformatted(root);
            std::string body = out ? out : "{}";
            free(out);
            cJSON_Delete(root);
            return SendJsonResponse(req, body);
        },
        .user_ctx = ctx,
    };

    httpd_uri_t post_chat = {
        .uri = "/api/chat",
        .method = HTTP_POST,
        .handler = [](httpd_req_t* req) -> esp_err_t {
            auto* c = static_cast<PortalContext*>(req->user_ctx);
            std::string body = ReadRequestBody(req);
            cJSON* json = cJSON_Parse(body.c_str());
            if (!json) {
                return SendJsonResponse(req, "{\"reply\":\"\",\"error\":\"invalid_json\"}", 400);
            }

            std::string text;
            const cJSON* jtext = cJSON_GetObjectItemCaseSensitive(json, "text");
            if (cJSON_IsString(jtext)) text = jtext->valuestring;
            cJSON_Delete(json);

            if (text.empty()) {
                return SendJsonResponse(req, "{\"reply\":\"\",\"error\":\"empty_text\"}", 400);
            }

            std::string reply = (c && c->on_chat) ? c->on_chat(text) : "chat_handler_missing";
            cJSON* root = cJSON_CreateObject();
            cJSON_AddStringToObject(root, "reply", reply.c_str());
            char* out = cJSON_PrintUnformatted(root);
            std::string resp = out ? out : "{\"reply\":\"\"}";
            free(out);
            cJSON_Delete(root);
            return SendJsonResponse(req, resp);
        },
        .user_ctx = ctx,
    };

    httpd_register_uri_handler(server, &get_config);
    httpd_register_uri_handler(server, &post_config);
    httpd_register_uri_handler(server, &post_control);
    httpd_register_uri_handler(server, &post_ota_check);
    httpd_register_uri_handler(server, &post_chat);
}
