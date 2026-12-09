#include "game/Match.h"

#include <algorithm>

namespace wow::game
{
    void MatchOptions::Write(std::vector<uint8_t>& out) const
    {
        out.push_back(uint8_t(speed));
        out.push_back(uint8_t(pause));
        out.push_back(uint8_t((skipBriefings ? 1 : 0) | (std::clamp(sides, 0, SidesCount - 1) << 1)));   // (round 609: bits 1-4 the sides)
        // (round 361) Constant's speed after them; the other rules' records are as before
        if (speed == SpeedControl::Constant) out.push_back(uint8_t(std::clamp(constantSpeed, 1, 10)));
    }

    std::optional<MatchOptions> MatchOptions::Read(const std::vector<uint8_t>& d, size_t& pos)
    {
        if (pos + 3 > d.size() || d[pos] > 4 || d[pos + 1] > 2 || (d[pos + 2] >> 1) >= SidesCount) return std::nullopt;
        MatchOptions o;
        o.speed = SpeedControl(d[pos]);
        o.pause = PauseControl(d[pos + 1]);
        o.skipBriefings = (d[pos + 2] & 1) != 0;
        o.sides = d[pos + 2] >> 1;
        pos += 3;
        if (o.speed == SpeedControl::Constant)
        {
            if (pos >= d.size() || d[pos] < 1 || d[pos] > 10) return std::nullopt;
            o.constantSpeed = d[pos++];
        }
        return o;
    }

    SideEdge EdgeOf(int sides)
    {
        // 2-4: the Humans 10, 20, 30% ahead; 5-6: the Martians 10, 20% ahead
        switch (sides)
        {
        case 2: return { 0, 0.10 };
        case 3: return { 0, 0.20 };
        case 4: return { 0, 0.30 };
        case 5: return { 1, 0.10 };
        case 6: return { 1, 0.20 };
        default: return {};
        }
    }

    std::optional<Match::Request> Match::AskedOf(int player) const
    {
        if (pending && pending->from != player) return pending;
        return std::nullopt;
    }

    void Match::Carry(int kind, int value, std::vector<Command>& out)
    {
        auto both = [&](uint16_t code, int a) {
            out.push_back(Command{ code, 0, {}, { a } });
            out.push_back(Command{ code, 1, {}, { a } });
        };
        switch (kind)
        {
        case Speed:
            out.push_back(Command{ MapSpeed, 0, {}, { value, 0 } });
            if (value == 0) both(MapTime, 0);
            break;
        case Time: timeOn = value != 0; both(MapTime, value != 0 ? 1 : 0); break;
        case Advance:
            out.push_back(Command{ MapAdvance, 0, {}, {} });
            out.push_back(Command{ MapTime, 1, {}, { 0 } });
            timeOn = false;
            break;
        case Pause: paused = value != 0; break;
        case Return: out.push_back(Command{ BattleReturn, 0, {}, {} }); break;
        case Resolve: out.push_back(Command{ BattleResolve, 0, {}, {} }); break;
        default: break;
        }
    }

    std::vector<Command> Match::Process(const std::vector<Command>& in, uint32_t tick)
    {
        std::vector<Command> out;
        // (round 361) Constant: the clock at the host's speed and on, set at the start and once a second after (the
        // war map's own stops, a battle's return, a pause ended), whenever the match runs; the same on both machines
        if (opts.speed == SpeedControl::Constant && !paused && !AnyVisiting() && (!constantSet || tick % 30 == 0))
        {
            constantSet = true;
            Carry(Speed, std::clamp(opts.constantSpeed, 1, 10), out);
            Carry(Time, 1, out);
        }
        if (pending && tick - pending->since > RequestTicks)
        {
            notices.push_back(Notice{ pending->from, pending->kind, pending->value, false, true });
            pending.reset();
        }
        // (update 299, the playtest: two questions crossing, the later took the earlier's place and its asker
        // never heard) a question while the other player's waits isn't asked; the asker is told so
        auto request = [&](const Command& c, int kind, int value) {
            if (pending)
            {
                // (update 300) and one's own still waiting isn't replaced: the other player's box would go on
                // showing the first, and an answer to it would answer the second
                Notice busy{ c.player, kind, value };
                if (pending->from != c.player) busy.busy = true;
                else busy.ownBusy = true;
                notices.push_back(busy);
                return false;
            }
            pending = Request{ c.player, kind, value, tick };
            Notice asked{ c.player, kind, value };      // (every question's "Asked the other player.", update 300)
            asked.asked = true;
            notices.push_back(asked);
            return true;
        };
        for (const Command& c : in)
        {
            const int a = c.args[0], b = c.args[1];
            // (update 283) while a player is on a battle map: nothing that would run the game on
            if (AnyVisiting())
            {
                const bool runs = (c.code == MapSpeed) || (c.code == MapTime && a) || c.code == MapAdvance || c.code == MapBattle ||
                                  (c.code == MatchPause && !a) || (c.code == MatchPropose && a == Pause && !b) ||
                                  (c.code == MatchAnswer && b && pending && pending->kind == Pause && !pending->value);
                if (runs)
                {
                    notices.push_back(Notice{ c.player, c.code == MatchPause ? int(Pause) : 0, 0, false, false, true });
                    continue;
                }
            }
            switch (c.code)
            {
            case MapSpeed:
            case MapTime:
            case MapAdvance:
            {
                const int kind = c.code == MapSpeed ? Speed : c.code == MapTime ? Time : Advance;
                const int value = c.code == MapAdvance ? 0 : a;
                switch (opts.speed)
                {
                case SpeedControl::Original:
                    // each player's switch is their own vote (0x8050 / 0x8054), and two "on"s run the clock at
                    // speed 10 (0x419D5B); the slider and Advance Time do nothing
                    if (c.code == MapTime)
                    {
                        out.push_back(c);
                        if (a) out.push_back(Command{ MapSpeed, 0, {}, { 10, 0 } });
                    }
                    break;
                case SpeedControl::Host:
                    if (c.player == 0)
                    {
                        Carry(kind, value, out);
                        if (c.code == MapSpeed && b) Carry(Time, 1, out);
                    }
                    break;
                case SpeedControl::Either:
                    Carry(kind, value, out);
                    if (c.code == MapSpeed && b) Carry(Time, 1, out);
                    break;
                case SpeedControl::Agreed:
                    // the digits ask for the speed with time on: asked as the speed, and time on with it
                    request(c, kind, c.code == MapSpeed && b ? -1 - value : value);
                    break;
                case SpeedControl::Constant:
                    break;      // (round 361: the host's speed for the whole match; a player's change does nothing)
                }
                break;
            }
            case MatchPause:
                if (opts.pause == PauseControl::Either) paused = a != 0;
                else if (opts.pause == PauseControl::Agreed && (a != 0) != paused) request(c, Pause, a != 0 ? 1 : 0);
                break;
            case MatchVisit:
                // (entering pauses the match, should a resume have crossed it)
                if (c.player <= 1) visiting[c.player] = a != 0;
                if (a) paused = true;
                break;
            case MatchPropose:
                request(c, a, b);
                break;
            case MatchAnswer:
                if (pending && pending->from != c.player && pending->kind == a)
                {
                    if (b)
                    {
                        const int v = pending->value;
                        if (pending->kind == Speed && v < 0) { Carry(Speed, -1 - v, out); Carry(Time, 1, out); }
                        else Carry(pending->kind, v, out);
                    }
                    notices.push_back(Notice{ pending->from, pending->kind, pending->value, b != 0 });
                    pending.reset();
                }
                break;
            default:
                out.push_back(c);
                break;
            }
        }
        return out;
    }
}
