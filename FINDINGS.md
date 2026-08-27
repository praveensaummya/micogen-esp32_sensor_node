# 🔍 Architecture & Code Findings — Mushroom Farm System

> Cross-repo review of **mr_farm_ccp**, **brain_esp32_cam**, and **swor_esp8266**
> Original review: branch `firebase` @ `5bd60e6` — 2026-08-27
> **🔄 UPDATED 2026-08-27 after remediation round 2** — statuses marked below.
> Round 1: brain Wi-Fi lifecycle + secrets + dead flow + cleanup; mr_farm NTP timestamps + publish loop.
> Round 2: mr_farm & swor secrets externalized; all remaining ESP-NOW leftovers removed.

---

## 1. System Overview

Three PlatformIO projects form one IoT system for mushroom farm monitoring & control:

| Repo                              | Hardware                                                                                | Role                                                                                                                      |
| --------------------------------- | --------------------------------------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------- |
| **mr_farm_ccp**             | ESP32 DevKit                                                                            | **Sensor node** — reads all farm sensors, publishes JSON over MQTT every 20 s, NTP-synced timestamps ✅ NEW |
| **brain_esp32_cam**         | ESP32 DevKit + SD_MMC + camera (camera unused in code)                                | **Hub / "Brain"** — runs PicoMQTT broker (:1883), CSV logging on SD, FTP server, NTP time master, command dispatch |
| **swor_esp8266**            | NodeMCU ESP8266 (`nodemcuv2`) + PCF8574 + DS3231 RTC + 2× PWM fans                      | **Actuator node** — 8 relays (active LOW via PCF8574 @ 0x27), fan speed control, RTC time backup                   |

### History

- Originally **ESP-NOW** based with binary `sensor_data_t` packets.
- Commit `fe57bdc` migrated the sensor link to **PicoMQTT**.
- Later commits added fan control (`afa3b75` brain) and NTP→RTC time sync consolidation (`f301827`).
- **2026-08-27 remediation:** brain got a single-owner `wifi_manager` module, gitignored
  `secrets.h`, a `relays/status` subscription, ESP-NOW/`esp8266_suwo` cleanup;
  mr_farm got `configTime()` epoch timestamps and a non-busy-spinning publish path.

---

## 2. Data Flow *(verified against source on all three repos)*

**Topology:** the brain **hosts the farm Wi-Fi itself** — `wifi_manager.cpp` (NEW, single
owner of all Wi-Fi lifecycle) runs `WiFi.mode(WIFI_AP_STA)` + `softAP("MushroomFarm_AP")`
**first in `setup()`**, before anything else touches Wi-Fi. Broker IP `192.168.4.1` is the
softAP address. Client nodes join that AP; the brain additionally runs STA to the home
router for internet/NTP/FTP.

```
                    ┌──────────────┐
                    │   INTERNET   │
                    └──────┬───────┘
                    HOME ROUTER (STA uplink)
                           ▲
┌──────────────────────────┴──────────────────────────────────┐
│ ② HUB / "BRAIN"  brain_esp32_cam · ESP32 DevKit + SD_MMC    │
│ ★ wifi_manager hosts the farm network (AP_STA, once):       │
│     softAP("MushroomFarm_AP") → 192.168.4.1                 │
│  PicoMQTT broker :1883 · CSV logging → SD_MMC               │
│  FTP server :21 · NTP master (+ DS3231 RTC fallback)        │
│  Relay/fan dispatch · scoring · serial CLI                  │
└──────────▲──────────────────────────────────────▲───────────┘
           │ Wi-Fi STA (joins brain AP)           │ Wi-Fi STA
┌──────────┴──────────────────────┐  ┌────────────▼───────────┐
│ ① SENSOR NODE  mr_farm_ccp     │  │ ③ ACTUATOR  swor_8266  │
│ AHT21+DHT22·DS18B20·ENS160·    │  │ PCF8574 8 relays (LOW) │
│ soil ADC·LDR·LCD               │  │ 2× PWM fans + tacho    │
│ ✅ NTP configTime() via brain  │  │ DS3231 RTC backup      │
│    uplink → epoch timestamps   │  │ millis pulse timers    │
└────────────────────────────────┘  └────────────────────────┘
```

**Message flows over MQTT (broker at `192.168.4.1:1883`, user `mushroom`):**

| #  | Path               | Topic (`mushroom_farm/…`)   | Direction                  | Cadence / Notes                                                    |
| -- | ------------------ | ----------------------------- | -------------------------- | ------------------------------------------------------------------ |
| F1 | Sensor telemetry   | `sensors/data`              | ① → broker → log/scoring | every 20 s, QoS 1. ✅ `timestamp` = real epoch s (NTP via brain uplink); uptime-s only as documented fallback |
| F2 | Node heartbeat     | `sensors/status` (LWT, retained, QoS 1) | ① → broker  | connected/disconnected; auto-detects node death                    |
| F3 | Relay commands     | `relays/control`            | broker → ③                | on demand (serial CLI or `system/commands`)                        |
| F4 | Relay confirmation | `relays/status`             | ③ → broker ✓ **SUBSCRIBED on brain** ✅ FIXED | logged per-relay confirmations (`{"relay_index","state"}`) |
| F5 | Fan commands       | `fans/control`              | broker → ③                | on demand                                                          |
| F6 | Fan telemetry      | `fans/status`               | ③ → broker ✓ subscribed  | every 10 s                                                         |
| F7 | Time push          | `time/sync`                 | broker → ③ → `rtc.adjust()` writes DS3231 | every 60 s while NTP synced                        |
| F8 | Time fallback      | `time/request` → `time/stored` | broker ⇄ ③            | when NTP fails; brain sets system clock from response              |

Broker subscriptions (brain, `mqtt_broker_pico.cpp::initialize()` — UPDATED):
`sensors/data`, `system/commands`, `time/stored`, `fans/status`, **`relays/status` ✅ NEW**.

### MQTT Topic Map (prefix `mushroom_farm/`)

| Topic suffix                          | Publisher → Subscriber                 | Payload                                                     |
| ------------------------------------- | --------------------------------------- | ----------------------------------------------------------- |
| `sensors/data`                      | mr_farm → brain                        | JSON: temp/hum ×2, soil, DS18B20, TVOC/eCO2/AQI, LDR, **epoch `timestamp`** ✅ |
| `sensors/status`                    | mr_farm → brain (LWT, retained, QoS 1) | connected / disconnected                                    |
| `relays/control`                    | brain → swor                           | relay index 0–7 or 255, CMD_ON/OFF/PULSE + duration ms      |
| `relays/status`                     | swor → brain ✓ **subscribed now** ✅ | `{relay_index, state, timestamp}` — logged as confirmation |
| `fans/control`                      | brain → swor                           | fan index + PWM speed                                       |
| `fans/status`                       | swor → brain (every 10 s)              | fan speeds / tacho                                          |
| `time/sync`                         | brain → swor                           | unix_time pushed from NTP (every 60 s while synced)         |
| `time/request` / `time/stored`      | brain ⇄ swor                           | RTC fallback round-trip (`unix_time` field)                 |
| `system/status` / `system/commands` | all ↔ all                              | health reports, remote commands                             |

QoS: sensor data QoS 1, relay status QoS 0.

---

## 3. ⚠️ Issues Found — with remediation status

### Critical

1. **✅ FIXED — Wi-Fi mode race (brain).**
   Now centralized in the new **`wifi_manager`** module
   (`brain_esp32_cam/src/communication/wifi_manager.cpp`):
   - `FarmWiFi::init()` runs FIRST in `setup()` — `WIFI_AP_STA` set exactly once, farm
     softAP up before SD card / broker / FTP touch Wi-Fi; STA join is non-blocking.
   - `sd_card.cpp` no longer calls `WiFi.mode(WIFI_STA)`; it waits via
     `FarmWiFi::ensureStaConnected()` which never downgrades the mode.
   - Broker `initialize()` only verifies/recovers the AP (no mode calls).
   - `FarmWiFi::maintain()` in `loop()` revives the softAP if it lost its address and
     gently reconnects the STA (`WiFi.reconnect()` touches only the STA interface).
   - `getAPStatus()` now reports real AP state (SSID, IP, client count) instead of
     the stale "AP: Disabled".
   - Boot order fixed: Wi-Fi → SD → broker → FTP → NTP (previously SD init blocked in
     STA up to 30 s before the AP existed, and a second STA pass could kill the AP).

2. **✅ FIXED — Hard-coded secrets.**
   - ✅ **brain**: all credentials moved to gitignored `include/secrets.h` (created locally
     with real values so the device still builds); committed `include/secrets_template.h`;
     `include/wifi_ap_config.h` (ESP-NOW-era, carried 2 more plaintext SSIDs) **deleted**;
     FTP password masked in serial output. Verified via `git check-ignore include/secrets.h`.
   - ✅ **mr_farm**: same pattern — gitignored `include/secrets.h` +
     `secrets_template.h`; `mqtt_config.h` now includes `secrets.h` instead of carrying
     `farm123`; inline `WiFi.begin("MushroomFarm_AP", …)` in `main.cpp` replaced with
     `MQTT_BROKER_SSID`/`MQTT_BROKER_PASSWORD` defines. Verified no credential literals
     remain in `src/` or `include/` (other than the secrets files themselves).
   - ✅ **swor**: same pattern — gitignored `include/secrets.h` + `secrets_template.h`
     (added to `.gitignore`); `mqtt_config.h` includes `secrets.h`; inline AP join in
     `main.cpp` replaced with defines. Verified via `git check-ignore`.

### Moderate

3. **✅ FIXED — Duplicate project inside the brain repo:** `brain_esp32_cam/esp8266_suwo/`
   deleted (9 tracked files removed).

4. **✅ FIXED — Dead ESP-NOW leftovers:**
   - ✅ **brain**: `initWiFiAfterESPNOW()` / `syncWiFiChannelWithESPNOW()` removed from
     `sd_card.cpp/.h` and `main.cpp`; stale `wifi_ap_config.h` deleted; READMEs updated.
   - ✅ **mr_farm**: `RECEIVER_SSID` and `getWiFiChannel()` removed from `main.cpp`;
     `ESP32_2_MAC`/`ESPNOW_TIMEOUT_MS` removed from `config.h` + `config_template.h`;
     stale "ESPNOW: OK" serial output and LCD prints replaced with real MQTT link status
     (`mqttClient.isConnectedToBroker()` → "MQTT:OK"/"MQTT:NO").
   - ✅ **swor**: `ESPNOW_MAX_PEERS`, `CONTROLLER_MAC_ARRAY`, and
     `getControllerMacAddress()` removed from `include/config.h` (verified unused).
   - Zero `ESPNOW` references remain across all three repos' `src/` + `include/`.

5. **✅ FIXED — mr_farm publish path blocks.**
   `loop()` retry logic rewritten: each iteration now runs `mqttClient.update()` (drives
   `mqtt.loop()` + reconnect handling) **before** attempting `publishSensorData()`, retries
   at 500 ms cadence, breaks on the PicoMQTT result code, and keeps the
   `checkAndFixConnection()` failure path. The old version re-published the same packet
   ~10× per 10 s timeout window without ever servicing the client, so retries could never
   succeed once disconnected.

6. **❌ OPEN — Camera never used despite project name:** `brain_esp32_cam` still contains no
   `esp_camera` include or init; SD_MMC runs in 1-bit mode (pins shared with camera buses —
   conflict risk if a camera is added later).

### Minor

7. **❌ OPEN — Duplicated constants across repos** (validation ranges, optimal growing
   conditions, topic names, relay/fan structs) still require manual sync.
8. **✅ FIXED (brain) — `MQTT_BROKER_IP "192.168.4.1"` comment** now correctly documents it
   as the static softAP IP assigned by `wifi_manager` (was "will be set dynamically").
9. **❌ OPEN — Stale data structures:** `data_payload.h::SensorData` superseded by
   `sensor_data_t`; unused library includes remain in mr_farm flow.
10. **✅ IMPROVED — Time fallback chain.** Sensor node now syncs NTP through the brain's
    uplink (`configTime()` in `setup()`), so `sensors/data` timestamps are real epoch
    seconds; the millis fallback is explicitly documented in `mqtt_config.h` as RELATIVE
    and uses a short `getLocalTime()` poll (the 5 s default block was a hidden stall).
    swor's RTC path unchanged (working as designed).

---

## 4. ✅ What's Good

- Clean module separation in the brain (`src/communication | storage | processing`), now
  including the single-owner `wifi_manager`.
- Sensible MQTT schema: LWT will message for offline detection, retained status, explicit QoS choices.
- **The relay control loop is now closed end-to-end** (command → confirmation logged).
- Data validation on both ends (range checks duplicated sender-side and broker-side).
- Redundant time strategy (NTP primary, DS3231 backup via MQTT round-trip, per-node NTP) is genuinely resilient.
- Active-LOW relay logic centralized behind `RELAY_ACTIVE_LOW`; pulse timers handled non-blocking with `millis()`.

---

## 5. ☁️ Cloud Plan (recommended next step)

Keep the local ESP32 broker as edge aggregator; add a bridge rather than making sensors internet-facing.

**Option A — Firebase (matches mr_farm branch intent):**
Node.js bridge service (`mqtt` client + `firebase-admin`) subscribes to LAN topics, writes each message to a Firestore `telemetry` collection, maintains a `latest/farm` doc for instant app loads, and sends FCM push alerts on threshold violations. Cloud-side commands written to Firestore get republished back to `mushroom_farm/relays/control`, closing the control loop without exposing devices. Run under `pm2` on a Raspberry Pi or cheap VPS.

**Option B — Managed MQTT:**
HiveMQ Cloud / EMQX Cloud free tier with Mosquitto LAN↔cloud bridging (bidirectional topic prefixes, TLS on 8883) plus Node-RED for rules/alerts/dashboard. Least firmware change, fastest to stand up.

**Preconditions before scaling out:**

- ~~Fix the Wi-Fi mode race on the brain~~ ✅ DONE (wifi_manager).
- ~~Externalize all credentials (issue #2)~~ ✅ DONE in all three repos.
- TLS on any cloud hop — LAN MQTT credentials must never leave the network unencrypted.
- ~~Remove the `esp8266_suwo/` duplicate~~ ✅ DONE.

---

## 6. Recommended Action Checklist

- [x] **Brain: centralize Wi-Fi lifecycle** — `wifi_manager` module; AP started once at boot
  in `WIFI_AP_STA`; no `WiFi.mode()` anywhere else; STA never downgrades the AP ✅
- [x] **Sensor node: `configTime()` NTP** via brain's uplink — `sensors/data` timestamps are
  real epoch values; uptime fallback documented as relative ✅
- [x] **Brain: subscribe to `relays/status`** — relay confirmations parsed and logged ✅
- [x] **Brain: move credentials to gitignored config / template files** (`secrets.h` +
  `secrets_template.h`) ✅
- [x] **mr_farm: move credentials** — gitignored `secrets.h` + `secrets_template.h`;
  `mqtt_config.h` includes secrets, inline AP join replaced with defines ✅
- [x] **swor: move credentials** — same pattern; `include/secrets.h` added to `.gitignore` ✅
- [x] **Delete remaining dead ESP-NOW code** — mr_farm (`RECEIVER_SSID`, `getWiFiChannel()`,
  `ESP32_2_MAC`, "ESPNOW" serial/LCD output) and swor (`ESPNOW_MAX_PEERS`,
  `CONTROLLER_MAC_ARRAY`, `getControllerMacAddress()`) ✅
- [x] **Delete dead ESP-NOW code and the nested `esp8266_suwo/` project** (brain side) ✅
- [x] **Fix mr_farm publish loop** to interleave `mqttClient.update()` instead of busy-spinning ✅
- [ ] Add cloud bridge (Firebase per branch intent) and dashboard app
- [ ] Unify shared constants into one synced header set across repos
- [ ] Decide camera fate (issue #6): implement capture or rename repo / drop SD_MMC 1-bit pin risk
