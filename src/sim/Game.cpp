#include "Game.h"

#include "Rules.h"

#include <algorithm>
#include <set>

namespace
{
Grid Blank(int value = 0) { return Grid(size_t(kGrid), std::vector<int>(size_t(kGrid), value)); }

bool Holds(const Level* lv, int code)
{
    if (!lv) return false;
    for (const Screen& s : lv->screens)
        for (const auto& row : s.grid)
            if (std::find(row.begin(), row.end(), code) != row.end()) return true;
    return false;
}

// What a run brings into `list[index]` when it starts there: every ability an earlier level of
// the list hands out (the time stop, 9999), as if those levels had been played.
bool TimeStopBefore(const Content& c, const std::vector<std::string>& list, size_t index)
{
    for (size_t i = 0; i < index && i < list.size(); ++i)
        if (Holds(c.FindLevel(list[i]), Tile::TimeStopPickup)) return true;
    return false;
}

// Hovering (item 9997) and switching by hand (9998), at `list[index]`: from the start when no level of
// the list holds the item (every level made before the items plays as it did), else once an earlier
// level of the list has handed it out.
bool AbleAt(const Content& c, const std::vector<std::string>& list, size_t index, int item)
{
    bool anywhere = false;
    for (size_t i = 0; i < list.size(); ++i)
        if (Holds(c.FindLevel(list[i]), item))
        {
            if (i < index) return true;
            anywhere = true;
        }
    return !anywhere;
}
}  // namespace

void Game::Init(const Content& content, uint64_t seed)
{
    content_ = &content;
    fx_.SetSeed(int64_t(seed));
    world_.rngAttack.SetSeed(int64_t(seed) * 2 + 1);
    world_.rngEnemy.SetSeed(int64_t(seed) * 2 + 2);
    palette_.Reset();
    phase_ = Phase::Idle;
}

const std::vector<std::string>& Game::List(GameMode m) const
{
    const Campaign& k = content_->campaign;
    if (m == GameMode::Test) return testList_;
    return m == GameMode::Normal ? k.normal : m == GameMode::Challenge ? k.challenge : k.secret;
}

const std::vector<std::string>& Game::ModeLevels() const { return List(mode_); }

const Level* Game::LevelAt(int index) const
{
    if (index == 0) return content_->FindLevel(content_->campaign.loading);
    const auto& list = List(mode_);
    if (index < 1 || index > int(list.size())) return nullptr;
    return content_->FindLevel(list[size_t(index - 1)]);
}

void Game::Push(GameEvent::Kind k, const std::string& file)
{
    GameEvent e;
    e.kind = k;
    e.file = file;
    events_.push_back(e);
}

std::vector<GameEvent> Game::TakeEvents()
{
    std::vector<GameEvent> out;
    out.swap(events_);
    return out;
}

// A new run. Every flag of the previous run is reset here: the original kept the time stop ability,
// the switch locks and the secret key from one game to the next.
void Game::Start(GameMode mode)
{
    ResetRun(mode);
    const Level* loading = LevelAt(0);
    shown_ = {loading ? loading->screens[0].grid : Blank()};
    shownMulti_ = false;
    shownUnits_.clear();
    BeginWipe(false);
}

bool Game::StartAt(GameMode mode, const std::string& level)
{
    if (!content_->FindLevel(level)) return false;
    const auto& list = List(mode);
    const auto it = std::find(list.begin(), list.end(), level);
    if (mode == GameMode::Test || it == list.end())
    {
        testList_ = {level};
        ResetRun(GameMode::Test);
        // A test run plays the level as its campaign does (the first mode that lists it).
        for (const auto* order : {&content_->campaign.normal, &content_->campaign.challenge})
        {
            const auto at = std::find(order->begin(), order->end(), level);
            if (at == order->end()) continue;
            const size_t index = size_t(at - order->begin());
            world_.timeStopAble = TimeStopBefore(*content_, *order, index);
            world_.hoverAble = AbleAt(*content_, *order, index, Tile::HoverPickup);
            world_.switchAble = AbleAt(*content_, *order, index, Tile::SwitchPickup);
            break;
        }
    }
    else
    {
        ResetRun(mode);
        index_ = int(it - list.begin());
        world_.timeStopAble = TimeStopBefore(*content_, list, size_t(index_));
        world_.hoverAble = AbleAt(*content_, list, size_t(index_), Tile::HoverPickup);
        world_.switchAble = AbleAt(*content_, list, size_t(index_), Tile::SwitchPickup);
    }
    StartLevel();
    return true;
}

void Game::ResetRun(GameMode mode)
{
    mode_ = mode;
    index_ = 0;
    finish_ = false;
    World& w = world_;
    w.special = mode == GameMode::Secret;
    w.modeItem = 0;
    w.timeStopAble = false;
    w.timeStop = -1000;
    w.hover = false;
    w.hoverAble = AbleAt(*content_, List(mode), 0, Tile::HoverPickup);
    w.switchAble = AbleAt(*content_, List(mode), 0, Tile::SwitchPickup);
    w.secretKey = false;
    w.deathAnimation = false;
    w.ResetLocks();
    deathsBefore_ = w.deaths;
    movesBefore_ = w.moveUnits;
    legacySwitch_ = 0;
    storyRun_.clear();
    storyQueue_.clear();
    palette_.Reset();
}

const char* Game::PhaseName() const
{
    switch (phase_)
    {
    case Phase::Idle: return "idle";
    case Phase::Wipe: return "wipe";
    case Phase::NumberWait: return "number-wait";
    case Phase::NumberShow: return "number-show";
    case Phase::Reveal: return "reveal";
    case Phase::Playing: return "playing";
    case Phase::Story: return "story";
    case Phase::Dying: return "dying";
    case Phase::Win: return "win";
    case Phase::Over: return "over";
    }
    return "?";
}

void Game::Stop()
{
    phase_ = Phase::Idle;
    storyQueue_.clear();
    shown_.clear();
    shownMulti_ = false;
}

// ---------------------------------------------------------------- the wipe out of a level

void Game::BeginWipe(bool fromWorld)
{
    if (fromWorld)
    {
        shown_ = world_.maps;
        shownMulti_ = world_.multi;
        shownUnits_.clear();
        for (const Screen& s : world_.level->screens) shownUnits_.push_back({s.x, s.y});
    }
    wipe_ = WipeKind(fx_.NextInt(3));
    row_ = col_ = steps_ = xMinus_ = yMinus_ = 0;
    spiralBack_ = false;
    phase_ = Phase::Wipe;
    phaseAcc_ = 0;
}

void Game::WipeStep()
{
    switch (wipe_)
    {
    case WipeKind::Rows:
        for (Grid& g : shown_) g[size_t(row_)][size_t(col_)] = Tile::Edge;
        if (++col_ == kGrid)
        {
            col_ = 0;
            if (++row_ == kGrid) EndWipe();
        }
        break;
    case WipeKind::Random:
        for (Grid& g : shown_)
        {
            // The original drew until it hit a cell that was not black yet, and spun forever once
            // none was left; a screen with black cells of its own never finished.
            bool any = false;
            for (const auto& row : g)
                for (int v : row) any = any || v != Tile::Edge;
            if (!any) continue;
            int r, c;
            do
            {
                r = fx_.NextInt(kGrid);
                c = fx_.NextInt(kGrid);
            } while (g[size_t(r)][size_t(c)] == Tile::Edge);
            g[size_t(r)][size_t(c)] = Tile::Edge;
        }
        if (++steps_ == kGrid * kGrid) EndWipe();
        break;
    case WipeKind::Spiral:
        if (InMap(col_, row_))
            for (Grid& g : shown_) g[size_t(row_)][size_t(col_)] = Tile::Edge;
        if (steps_ == kGrid * kGrid)
        {
            EndWipe();
            return;
        }
        if (!spiralBack_)
        {
            if (col_ != kGrid - xMinus_ - 1) ++col_;
            else if (++row_ == kGrid - yMinus_ - 1) { spiralBack_ = true; ++yMinus_; }
        }
        else
        {
            if (col_ != xMinus_) --col_;
            else if (--row_ == yMinus_) { spiralBack_ = false; ++xMinus_; }
        }
        ++steps_;
        break;
    }
}

// AnimationS.swusch(false)
void Game::EndWipe()
{
    steps_ = xMinus_ = yMinus_ = 0;
    invert_ = false;
    phaseAcc_ = 0;
    if (finish_)
    {
        winLevels_ = SmallNumber(content_->screens, cleared_);
        winDeaths_ = SmallNumber(content_->screens, world_.deaths);
        winPhase_ = 0;
        phase_ = Phase::Win;
        WinStep();
        return;
    }
    phase_ = Phase::NumberWait;
}

// ---------------------------------------------------------------- the level number and the reveal

Grid Game::NumberScreen(const Screens& s, int n)
{
    n = n < 0 ? 0 : n > kMaxNumber ? kMaxNumber : n;
    const Grid& a = s.digitsLarge[n / 10];
    const Grid& b = s.digitsLarge[n % 10];
    Grid g = Blank();
    for (int r = 0; r < kGrid; ++r)
    {
        g[size_t(r)][0] = Tile::Edge;
        for (int c = 0; c < 11; ++c)
        {
            g[size_t(r)][size_t(1 + c)] = a[size_t(r)][size_t(c)];
            g[size_t(r)][size_t(12 + c)] = b[size_t(r)][size_t(c)];
        }
        g[size_t(r)][kGrid - 1] = Tile::Edge;
    }
    return g;
}

Grid Game::SmallNumber(const Screens& s, int n)
{
    const std::string digits = std::to_string(n < 0 ? 0 : n);
    Grid g(5, std::vector<int>(5 * digits.size(), 0));
    for (size_t k = 0; k < digits.size(); ++k)
        for (int i = 0; i < 5; ++i)
            for (int j = 0; j < 5; ++j) g[size_t(i)][k * 5 + size_t(j)] = s.digitsSmall[digits[k] - '0'][size_t(i)][size_t(j)];
    return g;
}

void Game::StartNumber()
{
    const Grid number = NumberScreen(content_->screens, index_ + 1);
    for (Grid& g : shown_) g = number;
    phase_ = Phase::NumberShow;
    phaseAcc_ = 0;
}

void Game::RevealStep()
{
    const Level* next = LevelAt(index_ + 1);
    // A multi-screen level never showed its reveal: the main window keeps the number until it opens.
    if (next && !next->Multi())
        for (int one = startY_ - yMinus_; one <= startY_ + yMinus_; ++one)
            for (int second = startX_ - xMinus_; second <= startX_ + xMinus_; ++second)
            {
                if (!InMap(second, one)) continue;
                int& cell = shown_[0][size_t(one)][size_t(second)];
                if (cell != 0) cell = next->screens[0].grid[size_t(one)][size_t(second)];
            }
    ++xMinus_;
    ++yMinus_;
    ++steps_;
}

// AnimationS.swusch(true): the next level begins.
void Game::StartLevel()
{
    ++index_;
    const Level* lv = LevelAt(index_);
    if (!lv)
    {
        Stop();
        return;
    }
    World& w = world_;
    w.ForgetPending();
    w.modeItem = index_;
    w.hover = false;
    w.deathAnimation = false;
    w.Load(*content_, *lv);
    if (!w.special)
    {
        if (w.timeStop > -500) w.timeStop = -500;
        const auto& pool = content_->campaign.levelMusic;
        std::string file = lv->music;
        if (file.empty() && !pool.empty()) file = pool[size_t(fx_.NextInt(int(pool.size())))];
        if (!file.empty()) Push(GameEvent::MusicPlay, file);
    }
    else
    {
        w.timeStop = -1000;
    }
    deathsBefore_ = w.deaths;
    movesBefore_ = w.moveUnits;
    gravityAcc_ = legacyAcc_ = 0;
    legacySwitch_ = 0;
    shown_.clear();
    shownMulti_ = false;
    phase_ = Phase::Playing;
    QueueStory(StoryWhen::Level);
}

// ---------------------------------------------------------------- play

void Game::Key(GameKey key, int digit)
{
    if (phase_ == Phase::Story)
    {
        StoryKey();
        return;
    }
    if (phase_ != Phase::Playing) return;
    switch (key)
    {
    case GameKey::Digit: if (!legacy) ApplyInput(Input::Switch, digit); break;
    case GameKey::NextForward: if (!legacy) ApplyInput(Input::NextForward); break;
    case GameKey::NextBack: if (!legacy) ApplyInput(Input::NextBack); break;
    case GameKey::Hover: if (!legacy) ApplyInput(Input::Hover); break;
    case GameKey::Left: if (!legacy) { Move(Input::Left); Push(GameEvent::MusicSkip); } break;
    case GameKey::Right: if (!legacy) { Move(Input::Right); Push(GameEvent::MusicSkip); } break;
    case GameKey::Jump: Move(Input::Up); break;
    case GameKey::JumpW: if (!legacy) Move(Input::Up); break;
    case GameKey::TimeStop: ApplyInput(Input::TimeStop); break;
    case GameKey::WheelLeft: Move(Input::Left); Push(GameEvent::MusicSkip); break;
    case GameKey::WheelRight: Move(Input::Right); Push(GameEvent::MusicSkip); break;
    }
}

// OtherFunctions.Movement: the legacy controls switch players with a second jump inside 202 ms plus
// the wheel; until that window closes even gravity waits.
void Game::Move(Input in)
{
    if (!legacy)
    {
        ApplyInput(in);
        return;
    }
    if (in == Input::Up) ++legacySwitch_;
    if (legacySwitch_ > 1 && world_.switchAble)
    {
        if (in == Input::Right) ApplyInput(Input::RollBack);
        else if (in == Input::Left) ApplyInput(Input::RollForward);
        return;
    }
    ApplyInput(in);
}

void Game::ApplyInput(Input in, int arg)
{
    if (phase_ != Phase::Playing) return;
    const WorldSignals s = world_.Apply(in, arg);
    const bool tick = in == Input::Left || in == Input::Right || in == Input::Up || in == Input::Down;
    if (tick && !s.secretEntered) palette_.Tick(fx_);
    AfterStep(s);
}

void Game::AfterStep(const WorldSignals& s)
{
    World& w = world_;
    if (s.gameOver)
    {
        phase_ = Phase::Over;
        Push(GameEvent::GameOver);
        return;
    }
    if (s.secretEntered)
    {
        mode_ = GameMode::Secret;
        index_ = 0;
        w.modeItem = 0;
        // What the run has stays; what the secret levels never hand out is there from the start.
        w.hoverAble = w.hoverAble || AbleAt(*content_, List(mode_), 0, Tile::HoverPickup);
        w.switchAble = w.switchAble || AbleAt(*content_, List(mode_), 0, Tile::SwitchPickup);
        Push(GameEvent::MusicStop);
        const Level* loading = LevelAt(0);
        shown_ = {loading ? loading->screens[0].grid : Blank()};
        shownMulti_ = false;
        BeginWipe(false);
        return;
    }
    if (w.deathAnimation)
    {
        shown_ = w.maps;
        shownMulti_ = w.multi;
        shownUnits_.clear();
        for (const Screen& sc : w.level->screens) shownUnits_.push_back({sc.x, sc.y});
        steps_ = 0;
        phaseAcc_ = 0;
        phase_ = Phase::Dying;
        return;
    }
    const int last = int(List(mode_).size());
    if (s.levelComplete)
    {
        ++cleared_;
        finish_ = index_ >= last;
        GameEvent e;
        e.kind = GameEvent::Cleared;
        LevelCleared& c = e.cleared;
        c.mode = mode_;
        c.item = index_;
        c.level = w.level->name;
        c.deathsDuring = w.deaths - deathsBefore_;
        c.movesDuring = w.moveUnits - movesBefore_;
        c.totalCleared = cleared_;
        c.totalDeaths = w.deaths;
        c.totalMoves = w.moveUnits;
        c.finish = finish_;
        c.secret = w.special;
        if (!finish_) c.nextName = List(mode_)[size_t(index_)];
        events_.push_back(e);
        BeginWipe(true);
        return;
    }
    if (s.secretExit)
    {
        // The original read past the end of the secret list when its last level was left this way.
        finish_ = index_ >= last;
        BeginWipe(true);
    }
    if (phase_ == Phase::Playing)
        for (int code : s.picked) QueueStory(StoryWhen::Pickup, code);
}

// AnimationS.youDied: a square of death blocks grows from where the player died, on every screen.
void Game::DeathStep()
{
    ++steps_;
    const int n = steps_;
    const int dx = world_.diedX, dy = world_.diedY;
    for (Grid& g : shown_)
        for (int second = -n; second <= n; ++second)
            for (int one = -n; one <= n; ++one)
            {
                if (!InMap(dx + second, dy + one)) continue;
                int v = Tile::Wall;
                if (one != 0 || second != 0) v = n % 6 == 0 ? Tile::WalkerRight : Tile::DeathBlock;
                g[size_t(dy + one)][size_t(dx + second)] = v;
            }
    if (n == 25)
    {
        world_.deathAnimation = false;
        world_.ResetLocks();  // the level starts over, its doors with it
        world_.ResetLevel();
        shown_.clear();
        shownMulti_ = false;
        gravityAcc_ = 0;
        phase_ = Phase::Playing;
        QueueStory(StoryWhen::Death);
    }
}

// ---------------------------------------------------------------- the win screen

void Game::WinStep()
{
    if (winPhase_ < 10)
    {
        Grid g = content_->screens.win;
        for (auto& row : g)
            for (int& v : row)
                if (invert_) v = v == 0 ? Tile::Edge : 0;
        invert_ = !invert_;
        for (Grid& s : shown_) s = g;
    }
    else if (winPhase_ < 15) NumberPanel(content_->screens.levelsCleared, winLevels_);
    else if (winPhase_ < 20) NumberPanel(content_->screens.death, winDeaths_);
    else winPhase_ = 9;
    ++winPhase_;
}

// NumberStuff.numberAni, its centring included.
void Game::NumberPanel(const Grid& label, const Grid& digits)
{
    const int len = int(digits[0].size());
    Grid g = Blank();
    int b = 0;
    for (int i = 0; i < kGrid; ++i)
        for (int j = 0; j < kGrid; ++j)
        {
            int v = 0;
            if (i < 7) v = label[size_t(i)][size_t(j)];
            else if (i > 9 && i < 15 && j > 12 - len / 2 - 1)
            {
                if (j > 12 + len / 2 - 1) b = len - 1;
                v = digits[size_t(i - 10)][size_t(b)];
                if (++b > len - 1) b = 0;
            }
            else if (i > 16 && i < 23 && len > 24) v = content_->screens.gg[size_t(i - 17)][size_t(j)];
            if (invert_) v = v == 0 ? Tile::Edge : 0;
            g[size_t(i)][size_t(j)] = v;
        }
    invert_ = !invert_;
    for (Grid& s : shown_) s = g;
}

// ---------------------------------------------------------------- time

// ---------------------------------------------------------------- the story

namespace
{
int Chars(const std::string& utf8)
{
    int n = 0;
    for (unsigned char ch : utf8) n += (ch & 0xC0) != 0x80;
    return n;
}
}  // namespace

// Every entry for `when` here that has not spoken (this save, or this run in a test run) waits its turn,
// in the order of story.json; while one speaks, play stands still.
void Game::QueueStory(StoryWhen when, int object)
{
    if (!storyOn || !world_.level) return;
    const bool test = mode_ == GameMode::Test;
    for (const StoryEntry& e : content_->story)
    {
        if (e.when != when || e.lines.empty()) continue;
        if (!e.level.empty() && e.level != world_.level->name) continue;
        if (when == StoryWhen::Pickup && e.object != object) continue;
        if (storyRun_.count(e.id) || (!test && storySeen_.count(e.id))) continue;
        storyRun_.insert(e.id);
        if (!test)
        {
            storySeen_.insert(e.id);
            GameEvent ev;
            ev.kind = GameEvent::Story;
            ev.story = e.id;
            events_.push_back(ev);
        }
        storyQueue_.push_back(&e);
    }
    if (!storyQueue_.empty() && phase_ == Phase::Playing)
    {
        phase_ = Phase::Story;
        storyLine_ = 0;
        storyMs_ = 0;
    }
}

// A key while the story speaks: nothing in a line's first moments, then the rest of the line at once,
// then the next line; after the last one play goes on.
void Game::StoryKey()
{
    if (storyQueue_.empty() || storyMs_ < kStoryGuardMs) return;
    const StoryEntry& e = *storyQueue_.front();
    const double full = double(Chars(e.lines[storyLine_].text)) * kStoryCharMs;
    if (storyMs_ < full)
    {
        storyMs_ = full;
        return;
    }
    storyMs_ = 0;
    if (++storyLine_ < e.lines.size()) return;
    storyQueue_.erase(storyQueue_.begin());
    storyLine_ = 0;
    if (storyQueue_.empty())
    {
        phase_ = Phase::Playing;
        gravityAcc_ = 0;
    }
}

StoryNow Game::CurrentStory() const
{
    StoryNow n;
    if (phase_ != Phase::Story || storyQueue_.empty()) return n;
    const StoryEntry& e = *storyQueue_.front();
    const StoryLine& l = e.lines[storyLine_];
    n.on = true;
    n.id = e.id;
    n.mood = l.mood;
    n.text = l.text;
    n.ms = storyMs_;
    const int chars = Chars(l.text);
    n.typed = std::min(chars, int(storyMs_ / kStoryCharMs));
    n.done = n.typed >= chars;
    for (const PlayerUnit& p : world_.players)
        if (p.active) n.window = world_.multi ? p.z : 0;
    return n;
}

void Game::Update(double ms)
{
    if (phase_ == Phase::Idle || phase_ == Phase::Over) return;
    if (phase_ != Phase::Playing)
    {
        colorAcc_ += ms;
        while (colorAcc_ >= kColorTickMs)
        {
            colorAcc_ -= kColorTickMs;
            palette_.Tick(fx_);
        }
    }
    phaseAcc_ += ms;
    switch (phase_)
    {
    case Phase::Wipe:
        while (phase_ == Phase::Wipe && phaseAcc_ >= kWipeStepMs)
        {
            phaseAcc_ -= kWipeStepMs;
            WipeStep();
        }
        break;
    case Phase::NumberWait:
        if (phaseAcc_ >= kNumberWaitMs) StartNumber();
        break;
    case Phase::NumberShow:
        if (phaseAcc_ >= kNumberShowMs)
        {
            if (shownMulti_)
            {
                shown_ = {shown_[0]};
                shownMulti_ = false;
            }
            startX_ = fx_.NextInt(kGrid);
            startY_ = fx_.NextInt(kGrid);
            xMinus_ = yMinus_ = steps_ = 0;
            phase_ = Phase::Reveal;
            phaseAcc_ = 0;
            RevealStep();
        }
        break;
    case Phase::Reveal:
        while (phase_ == Phase::Reveal && phaseAcc_ >= kRevealStepMs)
        {
            phaseAcc_ -= kRevealStepMs;
            if (steps_ < kGrid) RevealStep();
            else StartLevel();
        }
        break;
    case Phase::Playing:
        legacyAcc_ += ms;
        while (legacyAcc_ >= kLegacyResetMs)
        {
            legacyAcc_ -= kLegacyResetMs;
            legacySwitch_ = 0;
        }
        gravityAcc_ += ms;
        while (phase_ == Phase::Playing && gravityAcc_ >= kGravityMs)
        {
            gravityAcc_ -= kGravityMs;
            Move(Input::Down);
        }
        break;
    case Phase::Story:
        storyMs_ += ms;  // only the line types itself: gravity, enemies and the time stop wait
        break;
    case Phase::Dying:
        while (phase_ == Phase::Dying && phaseAcc_ >= kDeathStepMs)
        {
            phaseAcc_ -= kDeathStepMs;
            DeathStep();
        }
        break;
    case Phase::Win:
        while (phaseAcc_ >= kWinPhaseMs)
        {
            phaseAcc_ -= kWinPhaseMs;
            WinStep();
        }
        break;
    default:
        break;
    }
}

// ---------------------------------------------------------------- output

GameView Game::View() const
{
    GameView v;
    if (phase_ == Phase::Idle || phase_ == Phase::Over) return v;
    std::vector<std::pair<int, int>> units;
    if (phase_ == Phase::Playing || phase_ == Phase::Story)
    {
        for (const Grid& g : world_.maps) v.grids.push_back(&g);
        for (const Screen& s : world_.level->screens) units.push_back({s.x, s.y});
        v.layout = world_.multi ? GameView::Multi : GameView::Main;
    }
    else
    {
        if (shown_.empty()) return v;
        if (shownMulti_)
        {
            for (const Grid& g : shown_) v.grids.push_back(&g);
            units = shownUnits_;
            v.layout = GameView::Multi;
        }
        else
        {
            v.grids.push_back(&shown_[0]);
            v.layout = GameView::Main;
        }
    }
    if (v.layout == GameView::Multi)
    {
        v.units = units;
        std::set<int> ys{0}, xs{0};
        for (const auto& u : units) { xs.insert(u.first); ys.insert(u.second); }
        v.stackHeights = int(ys.size());
        v.stackWidths = int(xs.size());
    }
    // OtherFunctions.Movement wrote this into every window title.
    const World& w = world_;
    std::string t = w.hover ? "HoverRush" : "GeoRush";
    if (w.timeStopAble && w.timeStop == -1000) t += " TIMESTOPABLE";
    else if (w.timeStopAble && w.timeStop < 0) t += " " + std::to_string(-w.timeStop);
    else if (w.timeStop > 0) t = "TimeRush: " + std::to_string(w.timeStop);
    v.title = t;
    return v;
}

Rgb Game::BaseColor(int code) const
{
    const TileDef* td = content_->tiles.Find(code);
    if (!td) return Color(code);
    switch (td->color.effect)
    {
    case ColorEffect::Key:
    case ColorEffect::Portal: return td->color.base;
    case ColorEffect::Button:
    {
        const TileDef* door = content_->tiles.Find(td->color.door);
        return door ? door->color.base : Color(code);
    }
    default: return Color(code);
    }
}

Rgb Game::Color(int code) const
{
    PaletteContext ctx;
    ctx.timeStop = world_.timeStop;
    ctx.timeStopAble = world_.timeStopAble;
    ctx.locks = world_.lock;
    ctx.secretFinale = world_.special && index_ == 3;
    ctx.deathsThisLevel = world_.deaths - deathsBefore_;
    return palette_.Color(content_->tiles, code, ctx);
}
