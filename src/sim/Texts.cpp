#include "Texts.h"

#include <cstdio>

namespace Texts
{
const char* const kLogIntro =
    "Please select the mode you want to play.\n"
    "\n"
    "Normal Mode:\n"
    "Has a variety of 20 Levels. For the first 15 Levels, every third one adds a new feature. "
    "Recommended to get used to the controls. Controls can be switched in the options.\n"
    "\n"
    "Challenge Mode:\n"
    "Has 15 Levels. This mode is a more experimental one with its own variety of new features.\n"
    "Legacy settings may not be sufficient for Challenge Mode. Because of that an extra Button is included.\n"
    "\n"
    "Once a mode was selected, log will be refreshed every completed Level.\n";

const char* const kAbout =
    "Hello World!\n"
    "This game, or at least the first 20 levels, was a semester projekt. The theme of the projekt was, "
    "to make a game for something called a Lumenaer-Board. This L-Board contains 24 x 24 big RGB Pixels. "
    "Additionally this L-Board only has two major inputs. A button and a wheel. Since I'm pretty new to "
    "programming and am doing this for about a year, starting with my last game, the controls may not be "
    "that smoothly. ^^\n"
    "\n"
    "About GeoRush:\n"
    "In this game you control blue colored 2D cubes. Your goal is to reach with each and every one of them "
    "a goal. Those switch their color every tick. Once a cube touches a goal, it can not be killed by "
    "enemies anymore, but can fall out of the world. On your journey you may encounter enemies, friends "
    "and many other things. To survive, just remember:\n"
    "\n"
    "Don't touch anything red or fall out of the world!\n"
    "\n"
    "\n"
    "\n"
    "Credits:\n"
    "\n"
    "Sounds used for the music by Looplicator:\n"
    "https://www.looplicator.com (Clickable)\n"
    "\n"
    "Other things by me Hi156 Gamenautica.\n"
    "\n";

const char* const kLegacyKeys =
    "Legacy control selected:\n"
    "\n"
    "Press SPACE to jump.\n"
    "Hold or spam SPACE to hover.\n"
    "Use MOUSE-WHEEL to move left or right.\n"
    "Use MOUSE-WHEEL while holding SPACE to switch character.\n"
    "In Challenge Mode: Press F to use ability once collected.\n";

const char* const kRecommendKeys =
    "Recommended control selected:\n"
    "\n"
    "Press SPACE or W to jump.\n"
    "Press SHIFT to hover. (Or use SPACE and W)\n"
    "Press F to use ability. (Once collected)\n"
    "Hold SPACE or W and press any key to hover only for one movement.\n"
    "Use MOUSE-WHEEL or A/D to move left or right.\n"
    "Use 1,2,3... or X/C to switch character.\n";

const char* const kLink = "https://www.looplicator.com";
const char* const kSecretWords = "O WK WMBWYF BWEVQOLR THJK XSQOKU";
const char* const kSecretFont = "His toung";

namespace
{
const char* const kFarewell =
    "Congratulations on beating one of my avatars. But this was only the beginning of a long journey.  "
    "Even though I may still slumber in eternal darkness, I am sure we will meet eventually.  "
    "But until then, farewell player.";

const char* ModeName(GameMode m)
{
    return m == GameMode::Normal ? "Normal" : m == GameMode::Challenge ? "Challenge" : m == GameMode::Secret ? "Secret" : "Test";
}
}  // namespace

std::string FormatTicks(double v)
{
    char b[64];
    if (v >= 1e7 || v <= -1e7) std::snprintf(b, sizeof b, "%.1E", v);
    else std::snprintf(b, sizeof b, "%.1f", v);
    return b;
}

std::string NextLevelLine(const std::string& name) { return "\nNext Level: " + name + "\n\n"; }

// RightPanel.levelClearedMessage. The original appended the entry twice for a mode's last level
// (once before and once after it noticed the finish); it is one entry now.
std::string Cleared(const LevelCleared& c)
{
    std::string s = "\n";
    s += std::string(ModeName(c.mode)) + "\n";
    s += "Level " + std::to_string(c.item) + " cleared!\n";
    s += "Deaths during Level: " + std::to_string(c.deathsDuring) + "\n";
    s += "Movement ticks during Level: " + FormatTicks(c.movesDuring) + "\n";
    s += "\n";
    if (c.finish && !c.secret)
        s += std::string("Congratulations! \nYou have beaten GeoRush on ") +
             (c.mode == GameMode::Challenge ? "Challenge" : "Normal") + " Mode!\n";
    s += "Total Levels cleared: " + std::to_string(c.totalCleared) + "\n";
    s += "Total Deaths: " + std::to_string(c.totalDeaths) + "\n";
    s += "Total Movement ticks: " + FormatTicks(c.totalMoves) + "\n";
    s += "\n";
    if (!c.nextName.empty()) s += "Next Level: " + c.nextName;
    s += "\n\n";
    if (c.finish && !c.secret)
    {
        if (c.mode == GameMode::Challenge)
            s += "I don't know what to say, except thank you. \nThank you for playing this little game of mine. "
                 "Im sure it cause some stress, getting through all those levels. But even then, I hope you had fun. "
                 "Because I did.\n";
        else
            s += "Good Job on beating the Normal Mode! \nNow that you have played through the easy Mode, which was "
                 "intended to be played on a big screen with nearly no inputs. How about trying the Challenge Mode?\n";
    }
    return s;
}

std::string SecretFarewell()
{
    std::string s;
    for (const char* p = kFarewell; *p; ++p)
    {
        if (!s.empty()) s += ' ';
        for (int bit = 7; bit >= 0; --bit) s += ((static_cast<unsigned char>(*p) >> bit) & 1) ? '1' : '0';
    }
    return s + "\n";
}

// RightPanel.shuffleString: Fisher-Yates over the characters.
std::string Shuffled(const std::string& s, JavaRandom& rng)
{
    std::string c = s;
    for (int i = int(c.size()) - 1; i > 0; --i)
    {
        const int j = rng.NextInt(i + 1);
        std::swap(c[size_t(i)], c[size_t(j)]);
    }
    return c;
}
}  // namespace Texts
