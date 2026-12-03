/**
 * FreshTrack — HTTP web server, REST API, auth, rate limiting
 */
#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <ESP8266WebServer.h>
#include "config.h"
#include "inventory.h"

class WebServerManager {
public:
    void begin();
    void loop() { _server.handleClient(); }
    void sendCORS();
private:
    ESP8266WebServer _server{HTTP_PORT};

    // Static content
    void _serveIndex();
    void _serveFile(const char* path, const char* contentType);

    // API handlers
    void _handleGetFoods();
    void _handleAddFood();
    void _handleUpdateFood();
    void _handleDeleteFood();
    void _handleConsumeFood();
    void _handleDiscardFood();
    void _handleDashboard();
    void _handleSensors();
    void _handleGetNotifications();
    void _handleNotificationsRead();
    void _handleNotificationsClear();
    void _handleGetTime();
    void _handleTimeSync();
    void _handleGetSettings();
    void _handlePostSettings();
    void _handleBuzzerMute();
    void _handleBuzzerTest();
    void _handleDevice();
    void _handleExport();
    void _handleImport();
    void _handleRestart();
    void _handleNotFound();

    // Helpers
    bool _requireAuth();
    bool _rateLimit(const char* bucket);
    bool _parseBody(size_t maxSize);
    void _jsonOk(const char* message);
    void _jsonError(uint16_t code, const char* message);
    void _escapeHtml(String& s);
    void _fillItemFromJson(FoodItem& item, JsonObject& o, bool partial, String& errOut);
    uint32_t _rateTimes[RATE_LIMIT_MAX_WRITES];
    uint8_t _rateCount;
    char _apiKey[33];
};

extern WebServerManager webServerManager;

#endif // WEB_SERVER_H
