#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "driver/twai.h"

/* ============================================================
 *  Hardware & Wi-Fi Configuration
 * ============================================================ */
#define CAN_TX_PIN          GPIO_NUM_21
#define CAN_RX_PIN          GPIO_NUM_22

static const char* AP_SSID  = "STM32_ECU_OTA";
static const char* AP_PASS  = "12345678";

/* ============================================================
 *  CAN FOTA Protocol Constants (Matches STM32 Bootloader & Com)
 * ============================================================ */
#define CAN_ID_FOTA_HEADER  0x400U
#define CAN_ID_FOTA_DATA    0x401U
#define CAN_ID_FOTA_CMD     0x402U
#define CAN_ID_FOTA_ACK     0x403U

#define FOTA_MAGIC_KEY      0x5AU
#define FOTA_ACK_READY      0x01U
#define FOTA_ACK_CHUNK_OK   0x02U
#define FOTA_ACK_DONE_OK    0x03U

#define MAX_FW_SIZE         (46U * 1024U)

WebServer server(80);

static uint8_t  fw_buffer[MAX_FW_SIZE];
static size_t   fw_size = 0;
static bool     fw_overflow = false;
static uint8_t  selected_node = 1;
static String   ota_result_json = "{\"ok\":false,\"msg\":\"No upload\"}";

/* ============================================================
 *  CRC32 (Polynomial 0xEDB88320 - Matches STM32 crc32.c)
 * ============================================================ */
static uint32_t calc_crc32(const uint8_t* data, size_t len) {
    uint32_t crc = 0xFFFFFFFFUL;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            crc = (crc & 1U) ? ((crc >> 1) ^ 0xEDB88320UL) : (crc >> 1);
        }
    }
    return crc ^ 0xFFFFFFFFUL;
}

/* ============================================================
 *  TWAI (CAN 500 kbps) Helpers
 * ============================================================ */
static bool can_init(void) {
    twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX_PIN, CAN_RX_PIN, TWAI_MODE_NORMAL);
    g_config.rx_queue_len = 20;
    twai_timing_config_t t_config = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK) return false;
    if (twai_start() != ESP_OK) return false;
    return true;
}

static bool can_send(uint32_t id, const uint8_t* data, uint8_t dlc) {
    twai_message_t msg = {};
    msg.identifier = id;
    msg.extd = 0;
    msg.rtr = 0;
    msg.data_length_code = dlc;
    memcpy(msg.data, data, dlc);
    return (twai_transmit(&msg, pdMS_TO_TICKS(100)) == ESP_OK);
}

static void can_flush_rx(void) {
    twai_message_t rx;
    while (twai_receive(&rx, 0) == ESP_OK) {}
}

static bool can_wait_ack(uint8_t node_id, uint8_t* out_status, uint32_t timeout_ms) {
    uint32_t start = millis();
    twai_message_t rx;
    while ((millis() - start) < timeout_ms) {
        if (twai_receive(&rx, pdMS_TO_TICKS(10)) == ESP_OK) {
            if (!rx.extd && rx.identifier == CAN_ID_FOTA_ACK && rx.data_length_code >= 2) {
                if (rx.data[0] == node_id) {
                    *out_status = rx.data[1];
                    return true;
                }
            }
        }
    }
    return false;
}

/* ============================================================
 *  OTA Execution over CAN
 * ============================================================ */
static bool run_can_fota(uint8_t node_id, const uint8_t* data, size_t len, String& msg_out) {
    if (len == 0 || len > MAX_FW_SIZE) {
        msg_out = "Invalid firmware size (must be 1..47104 bytes)";
        return false;
    }
    if (node_id < 1 || node_id > 3) {
        msg_out = "Invalid node ID";
        return false;
    }

    uint32_t crc = calc_crc32(data, len);
    can_flush_rx();

    /* 1. Command target ECU App to reset into Bootloader */
    uint8_t cmd[2] = { node_id, FOTA_MAGIC_KEY };
    can_send(CAN_ID_FOTA_CMD, cmd, 2);
    delay(150);

    /* 2. Send Header (0x400) with retry until Bootloader responds READY (0x01) */
    uint8_t hdr[8] = {
        (uint8_t)(len & 0xFFU),
        (uint8_t)((len >> 8) & 0xFFU),
        (uint8_t)((len >> 16) & 0xFFU),
        node_id,
        (uint8_t)(crc & 0xFFU),
        (uint8_t)((crc >> 8) & 0xFFU),
        (uint8_t)((crc >> 16) & 0xFFU),
        (uint8_t)((crc >> 24) & 0xFFU)
    };

    uint8_t ack_status = 0;
    bool ready = false;
    for (int attempt = 0; attempt < 10; attempt++) {
        can_send(CAN_ID_FOTA_HEADER, hdr, 8);
        /* Erase takes ~1s, wait up to 2000ms after header is accepted */
        if (can_wait_ack(node_id, &ack_status, 250)) {
            if (ack_status == FOTA_ACK_READY) {
                ready = true;
                break;
            }
            if (ack_status >= 0xE0) {
                msg_out = "Bootloader rejected header, code: 0x" + String(ack_status, HEX);
                return false;
            }
        }
    }
    if (!ready) {
        /* Wait once more in case flash erase took longer */
        if (can_wait_ack(node_id, &ack_status, 2000) && ack_status == FOTA_ACK_READY) {
            ready = true;
        }
    }
    if (!ready) {
        msg_out = "Timeout waiting for Bootloader READY ACK (0x403)";
        return false;
    }

    /* 3. Stream firmware chunks (8 bytes/frame) with per-frame ACK */
    size_t offset = 0;
    while (offset < len) {
        uint8_t chunk_len = (uint8_t)min((size_t)8, len - offset);
        if (!can_send(CAN_ID_FOTA_DATA, &data[offset], chunk_len)) {
            msg_out = "CAN TX failed at offset " + String(offset);
            return false;
        }
        if (!can_wait_ack(node_id, &ack_status, 500) || ack_status != FOTA_ACK_CHUNK_OK) {
            msg_out = "Chunk ACK failed at offset " + String(offset) + " (status=0x" + String(ack_status, HEX) + ")";
            return false;
        }
        offset += chunk_len;
    }

    /* 4. Wait for final CRC verification ACK */
    if (!can_wait_ack(node_id, &ack_status, 2000)) {
        msg_out = "Timeout waiting for final CRC ACK";
        return false;
    }
    if (ack_status != FOTA_ACK_DONE_OK) {
        msg_out = "Bootloader reported verification error: 0x" + String(ack_status, HEX);
        return false;
    }

    msg_out = "OTA Success! Size=" + String(len) + "B, CRC=0x" + String(crc, HEX);
    return true;
}

/* ============================================================
 *  Web UI & HTTP Handlers
 * ============================================================ */
static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>STM32 Multi-ECU CAN OTA</title>
  <style>
    body{font-family:system-ui,sans-serif;background:#0f172a;color:#e2e8f0;display:flex;justify-content:center;padding:32px 16px}
    .card{background:#1e293b;border-radius:12px;padding:24px;max-width:440px;width:100%;box-shadow:0 10px 25px rgba(0,0,0,.4)}
    h2{margin:0 0 16px;font-size:20px;color:#38bdf8}
    label{display:block;margin:12px 0 6px;font-size:14px;color:#94a3b8}
    select,input[type=file],button{width:100%;padding:10px;border-radius:8px;border:1px solid #334155;background:#0f172a;color:#f8fafc;box-sizing:border-box}
    button{margin-top:18px;background:#0284c7;border:none;font-weight:600;cursor:pointer}
    button:disabled{opacity:.5;cursor:wait}
    .status{margin-top:16px;padding:12px;border-radius:8px;background:#0f172a;font-size:13px;white-space:pre-wrap}
  </style>
</head>
<body>
  <div class="card">
    <h2>STM32 Multi-ECU CAN OTA</h2>
    <label for="node">Chon ECU dich:</label>
    <select id="node">
      <option value="1">Node 1 - EPS (Steering &amp; Throttle)</option>
      <option value="2">Node 2 - ABS (Motor &amp; Braking)</option>
      <option value="3">Node 3 - Airbag (Crash Detection)</option>
    </select>
    <label for="file">Chon file firmware (.bin):</label>
    <input type="file" id="file" accept=".bin">
    <button id="btn" onclick="upload()">Flash OTA qua CAN</button>
    <div class="status" id="st">San sang.</div>
  </div>
  <script>
    async function upload() {
      const f = document.getElementById('file').files[0];
      const n = document.getElementById('node').value;
      const st = document.getElementById('st');
      const btn = document.getElementById('btn');
      if (!f) { st.textContent = 'Vui long chon file .bin!'; return; }
      btn.disabled = true;
      st.textContent = 'Dang nap firmware cho Node ' + n + '... Vui long doi.';
      try {
        const fd = new FormData();
        fd.append('firmware', f);
        const res = await fetch('/ota?node=' + n, { method: 'POST', body: fd });
        const json = await res.json();
        st.textContent = (json.ok ? '[OK] ' : '[ERR] ') + json.msg;
      } catch (e) {
        st.textContent = '[ERR] Loi ket noi: ' + e;
      } finally {
        btn.disabled = false;
      }
    }
  </script>
</body>
</html>
)rawliteral";

void setup() {
    Serial.begin(115200);
    if (!can_init()) {
        Serial.println("[ERR] TWAI CAN init failed!");
    } else {
        Serial.println("[OK] TWAI CAN 500kbps started.");
    }

    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.print("[OK] Wi-Fi AP IP: ");
    Serial.println(WiFi.softAPIP());

    server.on("/", HTTP_GET, []() {
        server.send_P(200, "text/html", INDEX_HTML);
    });

    server.on("/ota", HTTP_POST,
        []() {
            server.send(200, "application/json", ota_result_json);
        },
        []() {
            HTTPUpload& up = server.upload();
            if (up.status == UPLOAD_FILE_START) {
                fw_size = 0;
                fw_overflow = false;
                selected_node = (uint8_t)server.arg("node").toInt();
            } else if (up.status == UPLOAD_FILE_WRITE) {
                if (fw_size + up.currentSize <= MAX_FW_SIZE) {
                    memcpy(&fw_buffer[fw_size], up.buf, up.currentSize);
                    fw_size += up.currentSize;
                } else {
                    fw_overflow = true;
                }
            } else if (up.status == UPLOAD_FILE_END) {
                String msg;
                bool ok = false;
                if (fw_overflow) {
                    msg = "Firmware exceeds 46KB limit";
                } else {
                    ok = run_can_fota(selected_node, fw_buffer, fw_size, msg);
                }
                ota_result_json = String("{\"ok\":") + (ok ? "true" : "false") + ",\"msg\":\"" + msg + "\"}";
                Serial.println(ota_result_json);
            }
        }
    );

    server.begin();
}

void loop() {
    server.handleClient();
}
