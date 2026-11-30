// The menu's log lines: the cleared message as the original wrote it, Java's number format, the
// farewell in binary and the scrambling of the secret mode.
#include "Test.h"
#include "sim/Texts.h"

#include <algorithm>

TEST(texts_ticks_print_like_a_java_double)
{
    CHECK_EQ(Texts::FormatTicks(12), std::string("12.0"));
    CHECK_EQ(Texts::FormatTicks(1.5), std::string("1.5"));
    CHECK_EQ(Texts::FormatTicks(0), std::string("0.0"));
}

TEST(texts_cleared_message_names_the_level_and_the_next_one)
{
    LevelCleared c;
    c.mode = GameMode::Normal;
    c.item = 3;
    c.deathsDuring = 1;
    c.movesDuring = 14;
    c.totalCleared = 3;
    c.totalDeaths = 2;
    c.totalMoves = 40;
    c.nextName = "Key";
    const std::string s = Texts::Cleared(c);
    CHECK(s.find("Normal\nLevel 3 cleared!\n") != std::string::npos);
    CHECK(s.find("Deaths during Level: 1\n") != std::string::npos);
    CHECK(s.find("Movement ticks during Level: 14.0\n") != std::string::npos);
    CHECK(s.find("Total Movement ticks: 40.0\n") != std::string::npos);
    CHECK(s.find("Next Level: Key") != std::string::npos);
    CHECK(s.find("Congratulations") == std::string::npos);

    c.finish = true;
    c.nextName.clear();
    c.mode = GameMode::Challenge;
    const std::string end = Texts::Cleared(c);
    CHECK(end.find("You have beaten GeoRush on Challenge Mode!") != std::string::npos);
    CHECK(end.find("Next Level") == std::string::npos);
    // One entry, not two: the original wrote the last level's message twice.
    CHECK_EQ(std::count(end.begin(), end.end(), '!') >= 2, true);
    CHECK(end.find("cleared!", end.find("cleared!") + 1) == std::string::npos);
}

TEST(texts_farewell_is_readable_binary)
{
    const std::string s = Texts::SecretFarewell();
    CHECK(!s.empty() && s.back() == '\n');
    std::string decoded;
    size_t i = 0;
    while (i + 8 <= s.size() && s[i] != '\n')
    {
        int v = 0;
        for (int b = 0; b < 8; ++b)
        {
            const char ch = s[i + size_t(b)];
            CHECK(ch == '0' || ch == '1');
            v = v * 2 + (ch == '1');
        }
        decoded += char(v);
        i += 8;
        if (i < s.size() && s[i] == ' ') ++i;
    }
    CHECK(decoded.size() > 10);
    for (char ch : decoded) CHECK((ch >= 32 && ch < 127) || ch == '\n');
}

TEST(texts_shuffle_keeps_every_character_and_follows_the_seed)
{
    const std::string text = Texts::kAbout;
    JavaRandom a(5), b(5), c(6);
    const std::string sa = Texts::Shuffled(text, a), sb = Texts::Shuffled(text, b), sc = Texts::Shuffled(text, c);
    CHECK_EQ(sa, sb);
    CHECK(sa != sc);
    CHECK(sa != text);
    std::string x = sa, y = text;
    std::sort(x.begin(), x.end());
    std::sort(y.begin(), y.end());
    CHECK_EQ(x, y);
}
