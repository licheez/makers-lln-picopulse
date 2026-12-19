/**
 * @file Arduino.h
 * @brief Declares the Arduino core subset used in native tests.
 */

#ifndef MAKERSLLN_PICOPULSE_TESTS_SUPPORT_ARDUINO_H
#define MAKERSLLN_PICOPULSE_TESTS_SUPPORT_ARDUINO_H

/** @brief Returns the simulated Arduino uptime in milliseconds. */
extern "C" unsigned long millis(void);

#endif // MAKERSLLN_PICOPULSE_TESTS_SUPPORT_ARDUINO_H
