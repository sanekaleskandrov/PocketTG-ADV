// SPDX-License-Identifier: GPL-3.0
// Cardputer ADV adaptation of pxn00's Telepager: "l" last sender,
// "p" previous recipient, or an explicit numeric Telegram chat ID.
#include <Arduino.h>
#include <M5Cardputer.h>
#include <WiFi.h>
#include <SPI.h>
#include <SD.h>
#include <ArduinoJson.h>
#include <esp_crt_bundle.h>
#include <esp_http_client.h>
#include <time.h>

static String token, draft, lastSender, previous, lastText, statusText;
static bool russian, configured;
static uint32_t nextPoll;
static int64_t offset;
static char response[12289];
static size_t received;
static bool overflowed;

static const char* tr(const char* en, const char* ru) {
    return russian ? ru : en;
}

static void render() {
    auto& d = M5Cardputer.Display;
    d.fillScreen(0x0863);
    d.setTextWrap(false);
    d.setTextColor(0x46d8);
    d.drawString("PocketTG / ADV", 5, 3);
    d.drawString(russian ? "Tab: EN" : "Tab: RU", 176, 3);
    d.setTextColor(0xfeab);
    d.drawString(statusText, 5, 21);
    d.setTextColor(0xffff);
    d.setClipRect(4, 38, 232, 46);
    d.setTextWrap(true);
    d.setCursor(5, 39);
    d.print(lastText);
    d.clearClipRect();
    d.setTextWrap(false);
    d.setTextColor(0x963f);
    d.drawString(tr("ID / l / p + text    Enter: send", "ID / l / p + текст   Enter: послать"), 5, 89);
    d.fillRect(3, 106, 234, 24, 0x10c6);
    d.setTextColor(0xffff);
    String visible = draft + "_";
    while (visible.length() && d.textWidth(visible) > 226) visible.remove(0, 1);
    d.drawString(visible, 7, 111);
}

static bool readSettings(String& ssid, String& password) {
    SPI.begin(40, 39, 14, 12);
    if (!SD.begin(12, SPI, 20000000)) return false;
    File f = SD.open("/pager.cfg", FILE_READ);
    if (!f || f.size() > 512) return false;
    ssid = f.readStringUntil('\n');
    password = f.readStringUntil('\n');
    token = f.readStringUntil('\n');
    String language = f.readStringUntil('\n');
    f.close();
    if (ssid.endsWith("\r")) ssid.remove(ssid.length()-1);
    if (password.endsWith("\r")) password.remove(password.length()-1);
    token.trim();
    language.trim();
    russian = language == "ru";
    if (!ssid.length() || ssid.length()>32 || password.length()>63 ||
        token.indexOf(':')<=0 || token.length()<20 || token.length()>128) return false;
    for (char c : token) {
        if (!isalnum((unsigned char)c) && c!=':' && c!='_' && c!='-') return false;
    }
    return true;
}

static esp_err_t onHttp(esp_http_client_event_t* event) {
    if (event->event_id != HTTP_EVENT_ON_DATA || event->data_len <= 0) return ESP_OK;
    if (size_t(event->data_len) >= sizeof(response)-received) {
        overflowed = true;
        return ESP_FAIL;
    }
    memcpy(response+received, event->data, event->data_len);
    received += event->data_len;
    return ESP_OK;
}

static bool telegram(const char* method, const String& body, JsonDocument& out) {
    String url = "https://api.telegram.org/bot" + token + "/" + method;
    esp_http_client_config_t cfg = {};
    cfg.url = url.c_str();
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
    cfg.disable_auto_redirect = true;
    cfg.timeout_ms = 5000;
    cfg.event_handler = onHttp;
    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client) return false;
    received = 0;
    overflowed = false;
    esp_http_client_set_method(client, HTTP_METHOD_POST);
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_post_field(client, body.c_str(), body.length());
    bool ok = esp_http_client_perform(client)==ESP_OK &&
              esp_http_client_get_status_code(client)==200 && !overflowed;
    esp_http_client_cleanup(client);
    response[received] = 0;
    return ok && !deserializeJson(out, response, received) && out["ok"].as<bool>();
}

static bool online() {
    if (WiFi.status()!=WL_CONNECTED) {
        statusText = tr("Waiting for WiFi", "Ожидание WiFi");
        return false;
    }
    if (time(nullptr)<1700000000) {
        statusText = tr("Syncing clock", "Сверка времени");
        return false;
    }
    return true;
}

static void pollBot() {
    if (!online()) return;
    String body = "{\"limit\":1,\"timeout\":0,\"allowed_updates\":[\"message\"],\"offset\":";
    body += String((long long)offset) + "}";
    JsonDocument doc;
    if (!telegram("getUpdates", body, doc)) {
        statusText = tr("Check bot or connection", "Проверь бота или сеть");
        return;
    }
    statusText = tr("Online", "В сети");
    JsonObject item = doc["result"][0].as<JsonObject>();
    if (!item || !item["update_id"].is<int64_t>()) return;
    offset = item["update_id"].as<int64_t>() + 1;
    JsonObject msg = item["message"].as<JsonObject>();
    if (!msg["chat"]["id"].is<int64_t>()) return;
    lastSender = String((long long)msg["chat"]["id"].as<int64_t>());
    const char* text = msg["text"] | (msg["caption"] | tr("[Attachment]", "[Вложение]"));
    lastText = lastSender + ": " + text;
}

static bool validChat(const String& id) {
    unsigned start = id.startsWith("-") ? 1 : 0;
    if (id.length()<=start || id.length()>20) return false;
    for (unsigned i=start; i<id.length(); ++i) if (!isDigit(id[i])) return false;
    return true;
}

static void sendDraft() {
    int split = draft.indexOf(' ');
    String id = split>0 ? draft.substring(0,split) : "";
    bool reply = id=="l";
    if (reply) id=lastSender;
    else if (id=="p") id=previous;
    String text = draft.substring(split+1);
    text.trim();
    if (!validChat(id) || !text.length()) {
        statusText = tr("Use: chatID text", "Нужно: ID текст");
        return;
    }
    if (!online()) return;
    JsonDocument request, result;
    request["chat_id"] = id;
    request["text"] = text;
    String body;
    serializeJson(request,body);
    if (!telegram("sendMessage",body,result)) {
        statusText = tr("Send failed - draft kept", "Сбой отправки, текст сохранён");
        return;
    }
    if (!reply) previous=id;
    lastText = String(tr("You > ", "Вы > ")) + id + ": " + text;
    statusText = tr("Sent", "Отправлено");
    draft = "";
}

void setup() {
    auto cfg = M5.config();
    M5Cardputer.begin(cfg,true);
    M5Cardputer.Display.setRotation(1);
    M5Cardputer.Display.setFont(&fonts::efontCN_12);
    String ssid, password;
    configured = readSettings(ssid,password);
    if (configured) {
        WiFi.persistent(false);
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(true);
        WiFi.begin(ssid.c_str(),password.c_str());
        configTime(0,0,"pool.ntp.org","time.google.com");
        statusText = tr("Connecting...", "Подключение...");
    } else {
        statusText = "Check /pager.cfg on microSD";
    }
    render();
}

void loop() {
    M5Cardputer.update();
    if (M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()) {
        auto& keys = M5Cardputer.Keyboard.keysState();
        if (keys.tab) {
            russian=!russian;
            statusText = configured ? tr("English", "Русский") : "Check /pager.cfg on microSD";
        } else if (configured) {
            if ((keys.del || keys.backspace) && draft.length()) draft.remove(draft.length()-1);
            for (char c : keys.word) if (c>=32 && c<127 && draft.length()<300) draft+=c;
            if (keys.enter) sendDraft();
            nextPoll = millis()+3000;
        }
        render();
    }
    if (configured && int32_t(millis()-nextPoll)>=0) {
        String oldStatus=statusText, oldText=lastText;
        pollBot();
        nextPoll=millis()+3500;
        if (oldStatus!=statusText || oldText!=lastText) render();
    }
    delay(8);
}
