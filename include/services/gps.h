/*
 * include/services/gps.h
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

#pragma once

#include <cstdint>

#include <HardwareSerial.h>

namespace services::gps {
    /** @brief Requested GNSS navigation solution rate in hertz. */
    constexpr uint8_t NAVIGATION_RATE_HZ = 5U;

    /** @brief Upper HDOP threshold for a good-quality position. */
    constexpr double HDOP_GOOD = 2.0;

    /** @brief Upper HDOP threshold for a fair-quality position. */
    constexpr double HDOP_FAIR = 5.0;

    /** @brief Minimum satellite count expected for a position fix. */
    constexpr uint8_t SAT_MIN_FIX = 4U;

    /** @brief Minimum speed used before accepting course as heading. */
    constexpr double MIN_HEADING_SPEED_KMH = 2.0;

    /**
     * @brief Thread-safe copy of a synchronized GNSS navigation solution.
     * @details Combines NAV-PVT and NAV-DOP data from the same GPS epoch.
     * Coordinates and heading are expressed in degrees, ellipsoid height
     * in metres and ground speed in kilometres per hour.
     * @note Check positionValid before using coordinates and timeValid
     * before using UTC time. A valid 2D position does not guarantee
     * a valid altitude.
     */
    struct Snapshot {
        double latitude;
        double longitude;
        double altitude;

        double heading;
        double speed;

        double hdop;
        double pdop;

        uint8_t fixType;
        uint8_t satellites;

        uint8_t hour;
        uint8_t minute;
        uint8_t second;

        bool positionValid;
        bool fixValid;
        bool timeValid;
    };

    /**
     * @brief Detects and configures the GNSS receiver over UART.
     * @details Automatically detects the receiver baud rate and enables
     * synchronized NAV-PVT and NAV-DOP output at NAVIGATION_RATE_HZ.
     * @note Successful initialization confirms configuration acknowledgement.
     * Satellite acquisition may still be pending.
     * @param uart      Hardware serial interface.
     * @param rx        UART RX pin.
     * @param tx        UART TX pin.
     * @param finalBaud Initial UART baud rate. GPS-GNSS configures the receiver at 115200 baud.
     * @param timeout   Overall initialization timeout in seconds.
     */
    void begin(HardwareSerial &uart, uint8_t rx, uint8_t tx, uint32_t finalBaud, uint32_t timeout = 10);

    /**
     * @brief Restarts UART communication and reconfigures the GNSS receiver.
     * @details Clears the cached navigation solution and restarts automatic
     * baud detection and receiver configuration.
     * @param uart      Hardware serial interface.
     * @param rx        UART RX pin.
     * @param tx        UART TX pin.
     * @param finalBaud Initial UART baud rate. GPS-GNSS configures the receiver at 115200 baud.
     * @param timeout   Initialization timeout in seconds, excluding the UART restart delay.
     * @return `true` when the GPS was successfully restarted, otherwise `false`.
     */
    bool restart(HardwareSerial &uart, uint8_t rx, uint8_t tx, uint32_t finalBaud, uint32_t timeout);

    /**
     * @brief Reports whether the GNSS receiver was initialized successfully.
     * @return `true` when the last initialization or restart succeeded.
     * @note This state does not guarantee an active data stream or a valid fix.
     */
    bool isInitialized();

    /**
     * @brief Processes synchronized GNSS navigation data.
     * @details Updates the snapshot cache independently of fix validity
     * and maintains automatic receiver reconnection. Missing synchronized
     * navigation pairs trigger receiver reconfiguration after three seconds.
     * @param timeoutMs Maximum polling time in milliseconds.
     * @return `true` when the latest processed pair in a polling iteration
     * reports a valid GNSS fix, otherwise `false`.
     */
    bool update(uint32_t timeoutMs = 10);

    /**
     * @brief Retrieves the latest synchronized GNSS navigation snapshot.
     * @details Cached data expires after three navigation intervals.
     * @param[out] snapshot Receives the cached solution or a zero-initialized
     * snapshot when data is unavailable or expired.
     * @return `true` when a fresh snapshot is available, otherwise `false`.
     * @note A fresh snapshot may contain an invalid GNSS fix.
     */
    bool getSnapshot(Snapshot &snapshot);

    /**
     * @brief Updates GNSS data and evaluates satellite acquisition progress.
     * @return Acquisition progress from 0 to 100 percent.
     * @note Completion requires a valid position with fix type 3 or 4,
     * at least SAT_MIN_FIX satellites and a positive HDOP below HDOP_FAIR.
     */
    uint8_t getAcquisitionProgress();
}
