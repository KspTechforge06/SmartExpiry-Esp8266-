# FreshTrack — REST API Reference

## Base URL

```
http://freshtrack.local
http://<ESP8266_IP_ADDRESS>
```

## Authentication

**For Local Network (Default):** All endpoints are accessible without authentication. The device is designed to operate on trusted local networks only and should NOT be exposed to the public internet.

**Write endpoints (POST, PUT)** would require the `X-FreshTrack-Key` header in production:

```
X-FreshTrack-Key: <api_key>
```

GET endpoints are always public (no authentication required).

The API key is generated on first boot and stored in `settings.json`. Retrieve it from the device via SSH or use the dashboard settings page to view/regenerate it.

**Security Note:** DELETE operations are not exposed via HTTP API. Item removal must be done through the web dashboard only.

## Response Format

All responses are JSON. Successful responses follow this format:

```json
{
  "success": true,
  "message": "Operation description",
  "data": {}
}
```

Error responses:

```json
{
  "success": false,
  "code": 400,
  "message": "Error description"
}
```

## Endpoints

### Foods — CRUD Operations

#### GET /api/foods

Retrieve all food items (active and inactive).

**Response:**
```json
{
  "items": [
    {
      "id": "food_0001",
      "name": "Milk",
      "category": "Dairy",
      "quantity": 2,
      "unit": "L",
      "purchaseDate": "2026-11-28",
      "expiryDate": "2026-12-07",
      "storageLocation": "Refrigerator",
      "notes": "Full-fat milk",
      "status": 0,
      "createdAt": 1796217600
    }
  ]
}
```

**Status values:**
- `0`: Active
- `1`: Consumed
- `2`: Discarded

---

#### POST /api/foods

Add a new food item.

**Request:**
```json
{
  "name": "Bread",
  "category": "Bakery",
  "quantity": 1,
  "unit": "pieces",
  "purchaseDate": "2026-12-02",
  "expiryDate": "2026-12-05",
  "storageLocation": "Kitchen Counter",
  "notes": "Whole wheat loaf"
}
```

**Response:**
```json
{
  "success": true,
  "message": "Food item added successfully"
}
```

**Validation:**
- `name`: Required, max 64 chars
- `expiryDate`: Required, format YYYY-MM-DD
- `quantity`: Required, 1–99999
- `unit`: Required (pieces, packets, g, kg, ml, L)
- `category`: One of Dairy, Bakery, Fruits, Vegetables, Meat, Beverages, Packaged foods, Frozen foods, Grains, Other

---

#### PUT /api/foods

Update an existing food item.

**Request:**
```json
{
  "id": "food_0001",
  "name": "Updated Milk",
  "quantity": 1,
  "expiryDate": "2026-12-10"
}
```

(Include only fields to update; others remain unchanged)

**Response:**
```json
{
  "success": true,
  "message": "Food item updated"
}
```

(Include only fields to update; others remain unchanged)

---

### Dashboard

#### GET /api/dashboard

Retrieve summary statistics for the dashboard.

**Response:**
```json
{
  "totalItems": 12,
  "freshByDate": 8,
  "expiringSoon": 2,
  "urgentItems": 1,
  "expiredItems": 1,
  "timeValid": true,
  "currentDate": "2026-12-03",
  "temperature": 27.5,
  "humidity": 62.0
}
```

---

### Sensors

#### GET /api/sensors

Retrieve current DHT11 sensor readings.

**Response:**
```json
{
  "temperature": 27.5,
  "humidity": 62.0,
  "valid": true,
  "connected": true
}
```

---

### Notifications

#### GET /api/notifications

Retrieve all notifications and alerts.

**Response:**
```json
{
  "notifications": [
    {
      "id": "n1234567890",
      "type": "expiry",
      "title": "1 Day",
      "body": "Milk expires in 1 day",
      "timestamp": 1796284800,
      "read": false
    }
  ]
}
```

---

#### POST /api/notifications/read

Mark all notifications as read.

**Response:**
```json
{
  "success": true,
  "message": "Notifications marked as read"
}
```

---

#### POST /api/notifications/clear

Clear all notifications.

**Response:**
```json
{
  "success": true,
  "message": "Notifications cleared"
}
```

---

### Time Management

#### GET /api/time

Retrieve current device time and sync status.

**Response:**
```json
{
  "valid": true,
  "timestamp": 1796284800,
  "localDate": "2026-12-03",
  "lastSync": 1796284800,
  "lastSyncSource": "ntp"
}
```

**lastSyncSource:**
- `"ntp"`: Synchronized via NTP
- `"browser"`: Synchronized via browser
- `""`: Never synced (time invalid)

---

#### POST /api/time/sync

Synchronize device time from browser.

**Request:**
```json
{
  "timestamp": 1796284800,
  "timezoneOffsetMinutes": 330
}
```

The `timestamp` is the current Unix timestamp (seconds since Jan 1, 1970 UTC).
`timezoneOffsetMinutes` is the browser's timezone offset (e.g., 330 for IST, -300 for EST).

**Response:**
```json
{
  "success": true,
  "message": "Time synchronized"
}
```

---

### Settings

#### GET /api/settings

Retrieve device settings.

**Response:**
```json
{
  "buzzerEnabled": true,
  "buzzerMuted": false,
  "tempWarn": 30.0,
  "humWarn": 75.0,
  "quietFrom": 23,
  "quietTo": 7
}
```

---

#### POST /api/settings

Update device settings.

**Request:**
```json
{
  "buzzerEnabled": true,
  "tempWarn": 32.0,
  "humWarn": 80.0
}
```

**Response:**
```json
{
  "success": true,
  "message": "Settings updated"
}
```

---

### Buzzer & Alerts

#### POST /api/buzzer/mute

Mute or unmute the buzzer.

**Request:**
```json
{
  "mute": true
}
```

**Response:**
```json
{
  "success": true,
  "message": "Buzzer muted"
}
```

---

#### POST /api/buzzer/test

Test the buzzer (emits 2 short beeps).

**Response:**
```json
{
  "success": true,
  "message": "Buzzer test started"
}
```

---

### Device Information

#### GET /api/device

Retrieve device information and status.

**Response:**
```json
{
  "name": "FreshTrack",
  "version": "1.0.0",
  "uptime": 3600,
  "heapFree": 15360,
  "sketchSize": 311296,
  "sketchFree": 221184,
  "wifiStatus": "connected",
  "localIP": "192.168.1.105",
  "wifiSignal": -55,
  "apIP": "192.168.4.1"
}
```

**wifiStatus:**
- `"connected"`: Connected to Wi-Fi network
- `"ap"`: Running as access point
- `"disconnected"`: No connection

---

### Data Management

#### GET /api/export

Export inventory as JSON.

**Response:** Raw JSON file (inventory.json)

**Usage:**
```javascript
fetch('/api/export')
  .then(res => res.json())
  .then(data => {
    const blob = new Blob([JSON.stringify(data)], { type: 'application/json' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = 'freshtrack-inventory.json';
    a.click();
  });
```

---

#### POST /api/import

Import inventory from JSON file.

**Request:** Multipart form data with `file` field

**Note:** Currently not fully implemented. Use export/backup for now.

---

### Device Control

#### POST /api/restart

Restart the ESP8266 device.

**Response:**
```json
{
  "success": true,
  "message": "Restarting..."
}
```

(Device will reconnect after ~10 seconds)

---

## HTTP Status Codes

| Code | Meaning |
|------|---------|
| 200 | OK — Request succeeded |
| 400 | Bad Request — Invalid JSON or validation error |
| 401 | Unauthorized — Missing or invalid API key |
| 404 | Not Found — Endpoint or resource doesn't exist |
| 413 | Payload Too Large — Request body exceeds limit |
| 429 | Too Many Requests — Rate limited |
| 500 | Internal Server Error — Device error |

---

## Rate Limiting

Write endpoints (POST, PUT, DELETE) are rate-limited to 20 requests per 10 seconds.

**Response when limited:**
```json
{
  "success": false,
  "code": 429,
  "message": "Rate limited"
}
```

---

## CORS

All endpoints return CORS headers to allow cross-origin requests:

```
Access-Control-Allow-Origin: *
Access-Control-Allow-Methods: GET, POST, PUT, DELETE
Access-Control-Allow-Headers: Content-Type, X-FreshTrack-Key
```

---

## Examples

### Add Food via curl

```bash
curl -X POST http://freshtrack.local/api/foods \
  -H "Content-Type: application/json" \
  -H "X-FreshTrack-Key: your_api_key_here" \
  -d '{
    "name": "Yogurt",
    "category": "Dairy",
    "quantity": 1,
    "unit": "kg",
    "purchaseDate": "2026-12-01",
    "expiryDate": "2026-12-15",
    "storageLocation": "Refrigerator"
  }'
```

### Sync Time via curl

```bash
curl -X POST http://freshtrack.local/api/time/sync \
  -H "Content-Type: application/json" \
  -d "{
    \"timestamp\": $(date +%s),
    \"timezoneOffsetMinutes\": 330
  }"
```

### Export Inventory via curl

```bash
curl http://freshtrack.local/api/export > backup.json
```

---

## Error Handling Best Practices

Always check `success` field:

```javascript
const response = await fetch('/api/foods', { method: 'POST', /* ... */ });
const result = await response.json();

if (!result.success) {
  console.error(`Error (${result.code}): ${result.message}`);
} else {
  console.log(result.message);
}
```

---

## Troubleshooting

**401 Unauthorized:**
- Ensure `X-FreshTrack-Key` header is included for write endpoints
- Verify the API key is correct (check device settings or logs)

**404 Not Found:**
- Verify the endpoint path is correct
- Ensure the device is running (`http://freshtrack.local` should load the dashboard)

**413 Payload Too Large:**
- Reduce JSON payload size
- Max sizes: 4096 bytes for inventory, 2048 for settings, 256 for time

**429 Rate Limited:**
- Wait 10 seconds before retrying
- Batch multiple updates into single requests

**500 Server Error:**
- Check serial monitor for firmware errors
- Restart the device

---

## Security & Safety

### Local Network Only
- **Design:** FreshTrack is designed for trusted local networks only
- **No HTTPS:** Traffic is unencrypted; use only on private Wi-Fi
- **No Authentication (Local):** Authentication is disabled by default for local network operation
- **Do NOT expose to public internet:** No firewall protection or cloud connectivity

### API Safety
- **Write endpoints disabled:** DELETE operations are not exposed via HTTP API
- **Input validation:** All POST/PUT requests are validated server-side
- **Rate limiting:** 20 write requests per 10 seconds per device
- **Payload limits:**
  - Inventory operations: 4096 bytes max
  - Settings operations: 2048 bytes max
  - Time sync: 256 bytes max

### Data Privacy
- **No external servers:** All data remains on the device
- **No cloud upload:** Inventory and settings are never transmitted externally
- **LittleFS storage:** Encrypted optional (not enabled by default)
- **API key:** Generated on boot and stored locally; never shared

### Recommended Security Practices
1. **Keep on private Wi-Fi:** Use WPA2/WPA3 encrypted network
2. **Change Wi-Fi credentials:** Modify default Wi-Fi SSID and password in `config.h` before deployment
3. **Disable unused endpoints:** Remove unnecessary API routes if not needed
4. **Use secure USB power:** Avoid untrusted USB ports
5. **Physical security:** Protect the device from unauthorized access

---

## Notes

- All timestamps are Unix seconds (UTC)
- Local date/time conversions use IST (UTC+5:30) by default
- JSON field names are case-sensitive
- Null/empty strings are accepted for optional fields
