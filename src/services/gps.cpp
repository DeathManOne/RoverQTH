/*
 * src/services/gps.cpp
 *
 * Copyright (c) 2026 DeathManOne
 * https://github.com/DeathManOne
 *
 * This file is part of the RoverQTH project.
 *
 * RoverQTH is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * RoverQTH is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with RoverQTH.
 * If not, see <https://www.gnu.org/licenses/>.
 */

#include <GPS-GNSS.h>

#include "services/dtc.h"
#include "services/gps.h"
#include "services/storage.h"
#include "utilities/dtc.h"

namespace dtc     = services::dtc;
namespace gps     = services::gps;
namespace storage = services::storage;
namespace uDtc    = utilities::dtc;

namespace {
    portMUX_TYPE _lock    = portMUX_INITIALIZER_UNLOCKED;
    HardwareSerial *_uart = nullptr;

    constexpr uint32_t NAVIGATION_INTERVAL_MS = 1000U / gps::NAVIGATION_RATE_HZ;
    constexpr uint32_t SNAPSHOT_TIMEOUT_MS    = 3U    * NAVIGATION_INTERVAL_MS;
    constexpr uint32_t PAIR_TIMEOUT_MS        = 3000U;

    gnss::UbxDecoder _decoder;
    gnss::UartInitializer _receiver(_decoder, NAVIGATION_INTERVAL_MS);
    gnss::UbxDecoder::FrameTimer _frameTimer(1000U, 18000U);

    uint32_t _snapshotTime = 0U;
    uint32_t _lastPairTime = 0U;
    bool _hasSnapshot      = false;
    bool _initialized      = false;
    gps::Snapshot _snapshot {};

    bool _readCache(const gnss::Navigation &nav) {
        gps::Snapshot next {};
        next.fixValid      = nav.fixValid;
        next.fixType       = nav.fixType;
        next.satellites    = nav.satellitesUsed;
        next.hdop          = nav.hdop();
        next.pdop          = nav.pdop();
        next.positionValid = nav.positionValid;

        if (next.positionValid) {
            next.altitude  = nav.ellipsoidHeight();
            next.heading   = nav.heading();
            next.speed     = nav.groundSpeedKmh();
            next.latitude  = nav.latitude();
            next.longitude = nav.longitude();
        }

        gnss::UtcDateTime utc {};
        if (nav.resolvedUtc(utc)) {
            next.hour      = utc.hour;
            next.minute    = utc.minute;
            next.second    = utc.second;
            next.timeValid = true;

            const uint32_t utcEpoch = uDtc::toEpochUTC(
                utc.year, utc.month,  utc.day,
                utc.hour, utc.minute, utc.second
            );

            if (utcEpoch != 0U)
                { dtc::sync(utcEpoch); }
        }

        portENTER_CRITICAL(&_lock);
        _snapshot     = next;
        _snapshotTime = millis();
        _hasSnapshot  = true;
        portEXIT_CRITICAL(&_lock);

        return next.fixValid;
    }

    void _resetCache() {
        portENTER_CRITICAL(&_lock);
        _snapshot     = {};
        _snapshotTime = 0U;
        _hasSnapshot  = false;
        portEXIT_CRITICAL(&_lock);
    }

    bool _initializeGPS(HardwareSerial &uart, const uint8_t rx, const uint8_t tx, const uint32_t finalBaud, const uint32_t timeout) {
        using State = gnss::UartInitializer::State;
        _uart       = &uart;

        _receiver.reset();
        _decoder.reset();

        uart.setRxBufferSize(1024);
        uart.begin(finalBaud, SERIAL_8N1, rx, tx);

        const uint32_t start = millis();
        do {
            switch (_receiver.poll(uart, millis())) {
                case State::Ready:
                    _lastPairTime = millis();
                    return true;
                case State::Detecting:
                case State::SetBaud:
                case State::SendingBaud:
                case State::Verifying:
                case State::SetNavigation:
                case State::WaitingAck:    break;
                default:                   return false;
            }
            delay(1);
        } while ((millis() - start) < timeout * 1000U);

        return false;
    }
}

void gps::begin(HardwareSerial &uart, const uint8_t rx, const uint8_t tx, const uint32_t finalBaud, const uint32_t timeout) {
    _initialized = _initializeGPS(uart, rx, tx, finalBaud, timeout);

    if (_initialized) {
        storage::appendLogRecord("GPS_READY");
        return;
    }

    storage::appendErrorRecord("GPS_INIT_FAILED");
}

bool gps::restart(HardwareSerial &uart, const uint8_t rx, const uint8_t tx, const uint32_t finalBaud, const uint32_t timeout) {
    _initialized = false;

    uart.end();
    delay(500);
    _resetCache();

    _initialized = _initializeGPS(uart, rx, tx, finalBaud, timeout);
    if (_initialized) {
        storage::appendLogRecord("GPS_RESTARTED");
        return true;
    }

    storage::appendErrorRecord("GPS_RESTART_FAILED");
    return false;
}

bool gps::isInitialized() {
    return _initialized;
}

bool gps::update(uint32_t timeoutMs) {
    if (!_initialized || !_uart)
        { return false; }
    const uint32_t start = millis();

    do {
        const uint32_t now = millis();
        if (_receiver.maintain(*_uart, now) == gnss::UartInitializer::State::Ready) {
            bool fixValid        = false;
            const uint32_t pairs = _decoder.pollPairsBlock(*_uart, _frameTimer, now, [&fixValid](const gnss::Navigation &nav) { fixValid = _readCache(nav); }, 1024);

            if (pairs > 0U) {
                _lastPairTime = now;
                if (fixValid)
                    { return true; }
            } else if ((now - _lastPairTime) >= PAIR_TIMEOUT_MS) {
                _receiver.reset();
                _resetCache();
                _lastPairTime = now;
            }
        } else {
            _lastPairTime = now;
            _resetCache();
        }
        delay(1);
    } while ((millis() - start) < timeoutMs);

    return false;
}

bool gps::getSnapshot(Snapshot& snapshot) {
    portENTER_CRITICAL(&_lock);

    if (_hasSnapshot && (millis() - _snapshotTime) >= SNAPSHOT_TIMEOUT_MS)
        { _hasSnapshot = false; }

    const bool available = _hasSnapshot;
    snapshot             = available ? _snapshot : Snapshot{};

    portEXIT_CRITICAL(&_lock);
    return available;
}

uint8_t gps::getAcquisitionProgress() {
    update();

    Snapshot snapshot {};
    if (!getSnapshot(snapshot))    { return 0; }

    uint8_t progress = 0;
    if (snapshot.satellites >= 1U) { progress += 10U; }
    if (snapshot.satellites >= 4U) { progress += 15U; }
    if (snapshot.satellites >= 8U) { progress += 10U; }

    const bool fix3D = snapshot.positionValid && (snapshot.fixType == 3U || snapshot.fixType == 4U);

    if (snapshot.positionValid)    { progress += 20U; }
    if (fix3D)                     { progress += 20U; }

    const bool goodHDOP      = snapshot.hdop > 0.0 && snapshot.hdop < gps::HDOP_FAIR;
    const bool excellentHDOP = snapshot.hdop > 0.0 && snapshot.hdop < gps::HDOP_GOOD;
    const bool goodPDOP      = snapshot.pdop > 0.0 && snapshot.pdop < 3.0;

    if (goodHDOP)      { progress += 10U; }
    if (excellentHDOP) { progress += 10U; }
    if (goodPDOP)      { progress += 5U; }

    if (fix3D && snapshot.satellites >= gps::SAT_MIN_FIX && goodHDOP)
        { return 100U; }
    return progress >= 100U ? 99U : progress;
}
