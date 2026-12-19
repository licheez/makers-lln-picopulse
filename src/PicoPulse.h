/**
 * @file PicoPulse.h
 * @brief Declares the non-blocking 8-bit pulse envelope generator.
 */

#ifndef MAKERSLLN_PICOPULSE_H
#define MAKERSLLN_PICOPULSE_H

#include <stdint.h>

namespace makerslln
{
    namespace picopulse
    {
        /**
         * @brief Generates an independent envelope with instant attack and gradual decay.
         *
         * Call either sync overload regularly. Each call reads millis() once and
         * applies all due halvings before processing any fresh sample. Intervals
         * follow 1, 2, 3, 5, 8, 13, 21 and 34 decay units. Odd levels round down.
         * The default full-scale envelope reaches zero after 609 ms.
         *
         * Elapsed time must be less than one full 32-bit millisecond wrap since
         * the last attack or scheduled decay while active. No background work
         * occurs. The caller drives any physical output.
         */
        class PicoPulse
        {
        public:
            /**
             * @brief Creates a silent envelope without reading the clock.
             * @param decayUnitMs First interval in milliseconds (default 7).
             *        Zero selects 1 ms. The maximum is 255 ms.
             * @param tolerance Largest ignored rise in amplitude units (0–255,
             *        default 10). Zero accepts any rise and 255 disables attacks.
             */
            explicit PicoPulse(uint8_t decayUnitMs = 7, uint8_t tolerance = 10);

            /**
             * @brief Applies elapsed decay and processes one fresh sample.
             * @param amplitude Measured level (0–255). Zero clears the reference
             *        without silencing an active envelope.
             * @return Current output level (0–255).
             *
             * The reference starts at zero and follows decreases immediately.
             * Small rises accumulate against the unchanged reference. A rise
             * strictly above tolerance updates the reference, even if masked.
             * Only a qualifying sample above the decayed level restarts timing.
             */
            uint8_t sync(uint8_t amplitude);

            /**
             * @brief Applies elapsed decay without changing the input reference,
             *        even when the envelope reaches zero.
             * @return Current output level (0–255).
             */
            uint8_t sync();

            /**
             * @brief Clears the reference, level and timing history without
             *        reading the clock. Both configuration values are retained.
             */
            void reset();

        private:
            /**
             * @brief Applies up to eight due halvings at their scheduled times.
             * @param now Current 32-bit millisecond timestamp, possibly wrapped.
             */
            void applyDecay(uint32_t now);

            /**
             * @brief Updates the reference and starts an attack if the rise qualifies
             *        and the sample exceeds the current output.
             * @param amplitude Fresh input level (0–255).
             * @param now Millisecond timestamp already used for decay.
             */
            void processInput(uint8_t amplitude, uint32_t now);

            /**
             * @brief Sets the level and restarts the interval sequence, preserving the reference.
             * @param amplitude Initial level (0–255). Zero selects idle.
             * @param now Start timestamp in milliseconds, or zero on reset.
             */
            void initializeEnvelope(uint8_t amplitude, uint32_t now);

            const uint8_t _decayUnitMs;   ///< Fixed first interval in milliseconds (1–255).
            const uint8_t _tolerance;     ///< Fixed maximum ignored rise (0–255).
            uint8_t _reference;           ///< Input baseline (0–255), retained after decay.
            uint8_t _level;               ///< Output level (0–255), zero when idle.
            uint16_t _previousIntervalMs; ///< Previous Fibonacci interval in ms (1–8670).
            uint16_t _currentIntervalMs;  ///< Next interval in ms (1–14025 including the final sum).
            uint32_t _lastDecayMs;        ///< Wrapping timestamp in ms of attack or last scheduled halving.
        };
    } // picopulse
} // makerslln

using makerslln::picopulse::PicoPulse;

#endif // MAKERSLLN_PICOPULSE_H
