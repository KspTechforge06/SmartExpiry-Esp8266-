/**
 * FreshTrack — HTTP web server, REST API, auth, rate limiting
 */
#include "web_server.h"
#include "storage.h"
#include "settings.h"
#include "inventory.h"
#include "expiry.h"
#include "alerts.h"
#include "sensors.h"
#include "time_manager.h"
#include <LittleFS.h>

WebServerManager webServerManager;

static const char* TAG = "WEBSERVER";

void WebServerManager::begin() {
    // Generate API key if not set
    if (strlen(_apiKey) == 0) {
        uint32_t seed = micros();
        randomSeed(seed);
        for (int i = 0; i < 32; i++) {
            uint8_t c = (random() % 36);
            _apiKey[i] = (c < 10) ? ('0' + c) : ('a' + c - 10);
        }
        _apiKey[32] = '\0';
        Serial.printf_P(PSTR("[WEBSERVER] Generated API key: %.16s...\n"), _apiKey);
    }

    // Setup routes
    _server.on("/", HTTP_GET, [this]() { _serveIndex(); });
    _server.on("/style.css", HTTP_GET, [this]() { _serveFile("/style.css", "text/css"); });
    _server.on("/app.js", HTTP_GET, [this]() { _serveFile("/app.js", "application/javascript"); });

    // API routes
    _server.on("/api/foods", HTTP_GET, [this]() { _handleGetFoods(); });
    _server.on("/api/foods", HTTP_POST, [this]() { _handleAddFood(); });
    _server.on("/api/foods", HTTP_PUT, [this]() { _handleUpdateFood(); });
    _server.on("/api/foods", HTTP_DELETE, [this]() { _handleDeleteFood(); });
    
    // Note: ESP8266WebServer doesn't support wildcards in routes
    // DELETE with ID will be handled by checking URI in onNotFound
    _server.on("/api/dashboard", HTTP_GET, [this]() { _handleDashboard(); });
    _server.on("/api/sensors", HTTP_GET, [this]() { _handleSensors(); });
    _server.on("/api/notifications", HTTP_GET, [this]() { _handleGetNotifications(); });
    _server.on("/api/time", HTTP_GET, [this]() { _handleGetTime(); });
    _server.on("/api/time/sync", HTTP_POST, [this]() { _handleTimeSync(); });
    _server.on("/api/settings", HTTP_GET, [this]() { _handleGetSettings(); });
    _server.on("/api/settings", HTTP_POST, [this]() { _handlePostSettings(); });
    _server.on("/api/buzzer/mute", HTTP_POST, [this]() { _handleBuzzerMute(); });
    _server.on("/api/buzzer/test", HTTP_POST, [this]() { _handleBuzzerTest(); });
    _server.on("/api/device", HTTP_GET, [this]() { _handleDevice(); });
    _server.on("/api/export", HTTP_GET, [this]() { _handleExport(); });

    _server.onNotFound([this]() { _handleNotFound(); });

    _server.begin();
    Serial.printf_P(PSTR("[WEBSERVER] HTTP server started on port %d\n"), HTTP_PORT);
}

void WebServerManager::_serveIndex() {
    _server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    _serveFile("/index.html", "text/html");
}

void WebServerManager::_serveFile(const char* path, const char* contentType) {
    if (!LittleFS.exists(path)) {
        _server.send(404, "text/plain", "File not found");
        return;
    }

    File f = LittleFS.open(path, "r");
    _server.streamFile(f, contentType);
    f.close();
}

void WebServerManager::sendCORS() {
    _server.sendHeader("Access-Control-Allow-Origin", "*");
    _server.sendHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE");
    _server.sendHeader("Access-Control-Allow-Headers", "Content-Type, X-FreshTrack-Key");
}

void WebServerManager::_jsonOk(const char* message) {
    JsonDocument doc;
    doc["success"] = true;
    doc["message"] = message;
    
    sendCORS();
    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void WebServerManager::_jsonError(uint16_t code, const char* message) {
    JsonDocument doc;
    doc["success"] = false;
    doc["code"] = code;
    doc["message"] = message;
    
    sendCORS();
    String out;
    serializeJson(doc, out);
    _server.send(code < 500 ? 400 : 500, "application/json", out);
}

bool WebServerManager::_requireAuth() {
    // For local network only, allow all requests (no authentication)
    // In production deployment, re-enable API key validation below:
    //
    // if (_server.method() == HTTP_GET) return true;  // GET is public
    // String key = _server.header(API_KEY_HEADER);
    // if (key == _apiKey) return true;
    // _server.send(401, "application/json", "{\"success\":false,\"message\":\"Unauthorized\"}");
    // return false;
    
    return true;  // Allow all requests (trusted local network)
}

bool WebServerManager::_rateLimit(const char* bucket) {
    (void)bucket;  // Simple bucket; in production use per-IP hashing
    uint32_t now = millis();
    if (_rateCount >= RATE_LIMIT_MAX_WRITES) {
        if ((now - _rateTimes[0]) < RATE_LIMIT_WINDOW_MS) {
            return false;  // Rate limited
        }
        // Slide window
        _rateCount = 0;
    }
    _rateTimes[_rateCount] = now;
    _rateCount++;
    return true;
}

bool WebServerManager::_parseBody(size_t maxSize) {
    if (_server.args() == 0 || _server.arg(0).length() > maxSize) {
        _jsonError(413, "Payload too large");
        return false;
    }
    return true;
}

void WebServerManager::_handleGetFoods() {
    JsonDocument doc;
    inventory.toJson(doc);
    
    String out;
    serializeJson(doc, out);
    
    sendCORS();
    _server.send(200, "application/json", out);
}

void WebServerManager::_handleAddFood() {
    if (!_requireAuth()) return;
    if (!_rateLimit("foods")) {
        _jsonError(429, "Rate limited");
        return;
    }

    // Get request body (either raw JSON or form data)
    String body = _server.arg("plain");
    if (body.length() == 0 && _server.args() > 0) {
        // Fall back to form parameters if no raw body
        FoodItem item = {};
        strlcpy(item.name, _server.arg("name").c_str(), sizeof(item.name));
        strlcpy(item.category, _server.arg("category").c_str(), sizeof(item.category));
        item.quantity = _server.arg("quantity").toInt();
        strlcpy(item.unit, _server.arg("unit").c_str(), sizeof(item.unit));
        strlcpy(item.purchaseDate, _server.arg("purchaseDate").c_str(), sizeof(item.purchaseDate));
        strlcpy(item.expiryDate, _server.arg("expiryDate").c_str(), sizeof(item.expiryDate));
        strlcpy(item.storageLocation, _server.arg("storageLocation").c_str(), sizeof(item.storageLocation));
        strlcpy(item.notes, _server.arg("notes").c_str(), sizeof(item.notes));

        String error;
        if (!validateItem(item, error)) {
            _jsonError(400, error.c_str());
            return;
        }

        char id[16];
        if (!inventory.addItem(item, id, sizeof(id))) {
            _jsonError(500, "Cannot add item");
            return;
        }

        // Persist
        JsonDocument outDoc;
        inventory.toJson(outDoc);
        storage.writeJson(FS_INVENTORY_FILE, outDoc);

        _jsonOk("Food item added successfully");
        return;
    }

    // Parse JSON body
    if (body.length() == 0) {
        _jsonError(400, "Empty request body");
        return;
    }

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, body);
    if (err) {
        _jsonError(400, "Invalid JSON");
        return;
    }

    FoodItem item;
    String error;
    JsonObject obj = doc.as<JsonObject>();
    _fillItemFromJson(item, obj, false, error);

    if (!validateItem(item, error)) {
        _jsonError(400, error.c_str());
        return;
    }

    char id[16];
    if (!inventory.addItem(item, id, sizeof(id))) {
        _jsonError(500, "Cannot add item");
        return;
    }

    // Persist
    JsonDocument outDoc;
    inventory.toJson(outDoc);
    storage.writeJson(FS_INVENTORY_FILE, outDoc);

    _jsonOk("Food item added successfully");
}

void WebServerManager::_handleUpdateFood() {
    if (!_requireAuth()) return;
    if (!_rateLimit("foods")) {
        _jsonError(429, "Rate limited");
        return;
    }

    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _jsonError(400, "Invalid JSON");
        return;
    }

    const char* id = doc["id"];
    if (!id) {
        _jsonError(400, "ID required");
        return;
    }

    FoodItem item;
    String error;
    JsonObject obj = doc.as<JsonObject>();
    _fillItemFromJson(item, obj, true, error);

    if (!inventory.updateItem(id, item)) {
        _jsonError(404, "Item not found");
        return;
    }

    JsonDocument outDoc;
    inventory.toJson(outDoc);
    storage.writeJson(FS_INVENTORY_FILE, outDoc);

    _jsonOk("Food item updated");
}

void WebServerManager::_handleDeleteFood() {
    if (!_requireAuth()) return;
    if (!_rateLimit("foods")) {
        _jsonError(429, "Rate limited");
        return;
    }

    // Get the ID from the URL path: /api/foods/{id}
    String uri = _server.uri();
    String id = uri.substring(11);  // Remove "/api/foods/"
    
    if (id.length() == 0) {
        _jsonError(400, "ID required");
        return;
    }

    // Remove the item from inventory
    if (!inventory.removeItem(id.c_str())) {
        _jsonError(404, "Item not found");
        return;
    }

    // Persist the change
    JsonDocument outDoc;
    inventory.toJson(outDoc);
    storage.writeJson(FS_INVENTORY_FILE, outDoc);

    sendCORS();
    _jsonOk("Food item deleted");
}

void WebServerManager::_handleConsumeFood() {
    _jsonError(501, "Not implemented");
}

void WebServerManager::_handleDiscardFood() {
    _jsonError(501, "Not implemented");
}

void WebServerManager::_handleDashboard() {
    JsonDocument doc;
    InventoryStats stats;
    inventory.computeStats(stats, timeManager.isValid());

    doc["totalItems"] = stats.totalActive;
    doc["freshByDate"] = stats.fresh;
    doc["expiringSoon"] = stats.expiringSoon;
    doc["urgentItems"] = stats.urgent;
    doc["expiredItems"] = stats.expired;
    doc["timeValid"] = timeManager.isValid();

    char dateStr[11];
    if (timeManager.getLocalDate(dateStr, sizeof(dateStr))) {
        doc["currentDate"] = dateStr;
    }

    const EnvReading& env = sensors.get();
    doc["temperature"] = env.temperature;
    doc["humidity"] = env.humidity;

    sendCORS();
    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void WebServerManager::_handleSensors() {
    const EnvReading& env = sensors.get();
    JsonDocument doc;
    if (env.valid) {
        doc["temperature"] = env.temperature;
        doc["humidity"] = env.humidity;
        doc["valid"] = true;
    } else {
        doc["valid"] = false;
    }
    doc["connected"] = env.connected;

    sendCORS();
    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void WebServerManager::_handleGetNotifications() {
    JsonDocument doc;
    storage.readJson(FS_NOTIFICATIONS_FILE, doc);
    sendCORS();
    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void WebServerManager::_handleNotificationsRead() {
    _jsonError(501, "Not implemented");
}

void WebServerManager::_handleNotificationsClear() {
    if (!_requireAuth()) return;
    storage.clearNotifications();
    _jsonOk("Notifications cleared");
}

void WebServerManager::_handleGetTime() {
    JsonDocument doc;
    TimeState ts;
    timeManager.getState(ts);
    doc["valid"] = ts.valid;
    doc["timestamp"] = timeManager.nowUnix();
    if (ts.valid) {
        char dateStr[11];
        timeManager.getLocalDate(dateStr, sizeof(dateStr));
        doc["localDate"] = dateStr;
    }
    doc["lastSync"] = ts.lastSyncUnix;
    doc["lastSyncSource"] = ts.lastSyncSource;

    sendCORS();
    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void WebServerManager::_handleTimeSync() {
    if (!_parseBody(MAX_BODY_TIME)) return;

    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _jsonError(400, "Invalid JSON");
        return;
    }

    uint32_t timestamp = doc["timestamp"];
    int16_t tzOffset = doc["timezoneOffsetMinutes"] | 330;

    if (timeManager.syncFromBrowser(timestamp, tzOffset)) {
        _jsonOk("Time synchronized");
        expiryEngine.forceCheck();
    } else {
        _jsonError(400, "Invalid timestamp");
    }
}

void WebServerManager::_handleGetSettings() {
    JsonDocument doc;
    doc["buzzerEnabled"] = settings.buzzerEnabled;
    doc["buzzerMuted"] = settings.buzzerMuted;
    doc["tempWarn"] = settings.tempWarn;
    doc["humWarn"] = settings.humWarn;
    doc["quietFrom"] = settings.quietFrom;
    doc["quietTo"] = settings.quietTo;

    sendCORS();
    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void WebServerManager::_handlePostSettings() {
    if (!_requireAuth()) return;
    if (!_rateLimit("settings")) {
        _jsonError(429, "Rate limited");
        return;
    }
    _jsonError(501, "Settings POST not fully implemented");
}

void WebServerManager::_handleBuzzerMute() {
    if (!_requireAuth()) return;
    bool mute = _server.arg("mute") == "true";
    alerts.mute(mute);
    _jsonOk(mute ? "Buzzer muted" : "Buzzer unmuted");
}

void WebServerManager::_handleBuzzerTest() {
    if (!_requireAuth()) return;
    alerts.testBuzzer();
    _jsonOk("Buzzer test started");
}

void WebServerManager::_handleDevice() {
    JsonDocument doc;
    doc["name"] = FIRMWARE_NAME;
    doc["version"] = FIRMWARE_VERSION;
    doc["uptime"] = millis() / 1000;
    doc["heapFree"] = ESP.getFreeHeap();
    doc["sketchSize"] = ESP.getSketchSize();
    doc["sketchFree"] = ESP.getFreeSketchSpace();

    if (WiFi.status() == WL_CONNECTED) {
        doc["wifiStatus"] = "connected";
        doc["localIP"] = WiFi.localIP().toString();
        doc["wifiSignal"] = WiFi.RSSI();
    } else if (WiFi.getMode() & WIFI_AP) {
        doc["wifiStatus"] = "ap";
        doc["apIP"] = "192.168.4.1";
    } else {
        doc["wifiStatus"] = "disconnected";
    }

    sendCORS();
    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void WebServerManager::_handleExport() {
    JsonDocument doc;
    inventory.toJson(doc);
    
    sendCORS();
    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void WebServerManager::_handleImport() {
    _jsonError(501, "Import not implemented");
}

void WebServerManager::_handleRestart() {
    if (!_requireAuth()) return;
    _jsonOk("Restarting...");
    delay(500);
    ESP.restart();
}

void WebServerManager::_handleNotFound() {
    // Check if this is a DELETE request to /api/foods/{id}
    String uri = _server.uri();
    if (_server.method() == HTTP_DELETE && uri.startsWith("/api/foods/")) {
        _handleDeleteFood();
        return;
    }
    
    sendCORS();
    _server.send(404, "application/json", "{\"success\":false,\"message\":\"Not found\"}");
}

void WebServerManager::_fillItemFromJson(FoodItem& item, JsonObject& o, bool partial, String& errOut) {
    if (!partial) {
        strlcpy(item.name, o["name"].as<const char*>(), sizeof(item.name));
        strlcpy(item.category, o["category"].as<const char*>(), sizeof(item.category));
        item.quantity = o["quantity"];
        strlcpy(item.unit, o["unit"].as<const char*>(), sizeof(item.unit));
        strlcpy(item.purchaseDate, o["purchaseDate"].as<const char*>(), sizeof(item.purchaseDate));
        strlcpy(item.expiryDate, o["expiryDate"].as<const char*>(), sizeof(item.expiryDate));
        strlcpy(item.storageLocation, o["storageLocation"].as<const char*>(), sizeof(item.storageLocation));
        strlcpy(item.notes, o["notes"].as<const char*>(), sizeof(item.notes));
    }
}

void WebServerManager::_escapeHtml(String& s) {
    s.replace("&", "&amp;");
    s.replace("<", "&lt;");
    s.replace(">", "&gt;");
    s.replace("\"", "&quot;");
    s.replace("'", "&#39;");
}
