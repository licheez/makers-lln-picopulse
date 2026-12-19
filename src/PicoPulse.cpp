/**
 * @file PicoPulse.cpp
 * @brief Implements pulse detection and Fibonacci-timed decay.
 */

#include "PicoPulse.h"
#include "infrastructure/ArduinoAdapter.h"

namespace makerslln
{
    namespace picopulse
    {
        namespace arduino = infrastructure::arduino;

        PicoPulse::PicoPulse(const uint8_t decayUnitMs, const uint8_t tolerance)
            : _decayUnitMs(decayUnitMs == 0 ? 1 : decayUnitMs),
              _tolerance(tolerance)
        {
            reset();
        }

        uint8_t PicoPulse::sync(const uint8_t amplitude)
        {
            const uint32_t now = arduino::millis();
            applyDecay(now);
            processInput(amplitude, now);
            return _level;
        }

        uint8_t PicoPulse::sync()
        {
            const uint32_t now = arduino::millis();
            applyDecay(now);
            return _level;
        }

        void PicoPulse::reset()
        {
            _reference = 0;
            initializeEnvelope(0, 0);
        }

        void PicoPulse::applyDecay(const uint32_t now)
        {
            while (_level > 0 && now - _lastDecayMs >= _currentIntervalMs)
            {
                // Keep the scheduled timestamp so late calls do not shift subsequent deadlines.
                _lastDecayMs += _currentIntervalMs;
                _level >>= 1;

                const uint16_t next = _previousIntervalMs + _currentIntervalMs;
                _previousIntervalMs = _currentIntervalMs;
                _currentIntervalMs = next;
            }
        }

        void PicoPulse::processInput(const uint8_t amplitude, const uint32_t now)
        {
            if (amplitude < _reference)
            {
                _reference = amplitude;
                return;
            }

            if (amplitude - _reference <= _tolerance)
                return;

            _reference = amplitude;
            if (amplitude > _level)
                initializeEnvelope(amplitude, now);
        }

        void PicoPulse::initializeEnvelope(const uint8_t amplitude, const uint32_t now)
        {
            _level = amplitude;
            _lastDecayMs = now;
            _previousIntervalMs = _decayUnitMs;
            _currentIntervalMs = _decayUnitMs;
        }
    } // picopulse
} // makerslln
