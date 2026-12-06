// SPDX-License-Identifier: GPL-3.0-only
// RealTimeAudioLab Erreger V1.0.1: common C/C++ compile-time configuration.
#ifndef RTAL_RELEASE_CONFIG_H
#define RTAL_RELEASE_CONFIG_H

// 0 = compiled out, 1 = enabled. Set here (all translation units), not in .ino.
#ifndef RTAL_SERIAL_DEBUG
#define RTAL_SERIAL_DEBUG 0
#endif
#ifndef RTAL_DSP_PROFILING
#define RTAL_DSP_PROFILING 0
#endif
#if (RTAL_SERIAL_DEBUG != 0 && RTAL_SERIAL_DEBUG != 1) || (RTAL_DSP_PROFILING != 0 && RTAL_DSP_PROFILING != 1)
#error "RTAL release switches must be 0 or 1"
#endif

// No evaluation of diagnostic arguments in release builds. Never put functional
// operations into these macros. Serial1 and USB MIDI are deliberately untouched.
#if RTAL_SERIAL_DEBUG
#define RTAL_LOG_BEGIN(...)   do { Serial.begin(__VA_ARGS__); } while (0)
#define RTAL_LOG_PRINTLN(...) do { Serial.println(__VA_ARGS__); } while (0)
#define RTAL_LOG_PRINTF(...)  do { Serial.printf(__VA_ARGS__); } while (0)
#else
#define RTAL_LOG_BEGIN(...)   do {} while (0)
#define RTAL_LOG_PRINTLN(...) do {} while (0)
#define RTAL_LOG_PRINTF(...)  do {} while (0)
#endif
#endif
