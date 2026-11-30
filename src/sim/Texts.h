// The menu's texts and the log line written when a level is cleared (the original RightPanel).
#pragma once
#include "Game.h"

#include <string>

namespace Texts
{
extern const char* const kLogIntro;
extern const char* const kAbout;
extern const char* const kLegacyKeys;
extern const char* const kRecommendKeys;
extern const char* const kLink;          // the one clickable address in kAbout
extern const char* const kSecretWords;   // shown in the his-toung font during the secret finale
extern const char* const kSecretFont;    // its family name

// The log entry for a cleared level, as the original wrote it. A beaten secret mode replaces the
// whole log with its farewell (SecretFarewell), so callers check `secret && finish` themselves.
std::string Cleared(const LevelCleared& c);
std::string SecretFarewell();  // the farewell, written in binary
std::string NextLevelLine(const std::string& name);  // appended when a run starts
std::string FormatTicks(double v);  // a Java double: 12 -> "12.0"
std::string Shuffled(const std::string& s, JavaRandom& rng);
}  // namespace Texts
