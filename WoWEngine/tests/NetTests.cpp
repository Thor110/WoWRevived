// The network game's commands and lockstep (src/game, docs/NETWORK.md Phases 1 and 2), with two made-up machines
// joined by a link that delays and reorders packets: no game data needed.
#include "Test.h"
#include "core/Hash.h"
#include "game/Command.h"
#include "game/Lockstep.h"
#include "game/Match.h"
#include "net/Link.h"
#include "core/Sha256.h"
#include "net/Session.h"

#include <algorithm>
#include <chrono>
#include <deque>
#include <thread>
#include <vector>

using namespace wow;
using namespace wow::game;

TEST("commands: written and read back the same, a short one refused")
{
    Command c{ BattleMove, 1, { 3, 7, 200 }, { 1500, -42, 0, 0, 0, 9 } };
    std::vector<uint8_t> bytes;
    c.Write(bytes);
    size_t pos = 0;
    auto back = Command::Read(bytes, pos);
    CHECK(back.has_value());
    CHECK_EQ(pos, bytes.size());
    CHECK_EQ(int(back->code), int(BattleMove));
    CHECK_EQ(int(back->player), 1);
    CHECK(back->ids == c.ids);
    CHECK(back->args == c.args);
    bytes.pop_back();
    pos = 0;
    CHECK(!Command::Read(bytes, pos).has_value());
    CHECK_EQ(pos, size_t(0));
}

TEST("lockstep: a packet written and read back; trailing bytes refused")
{
    Packet p{ 12, 1, 9, 0x1234567890ABCDEFull, { Command{ MapSpeed, 1, {}, { 5, 1 } }, Command{ MapAdvance, 1, {}, {} } } };
    std::vector<uint8_t> bytes;
    p.Write(bytes);
    auto back = Packet::Read(bytes);
    CHECK(back.has_value());
    CHECK_EQ(back->tick, 12u);
    CHECK_EQ(back->checksum, 0x1234567890ABCDEFull);
    CHECK_EQ(back->commands.size(), size_t(2));
    bytes.push_back(0);
    CHECK(!Packet::Read(bytes).has_value());
}

namespace
{
    // a machine: its lockstep and a made-up world whose state takes in each command in order
    struct Machine
    {
        Lockstep step;
        uint64_t state = 1;
        std::vector<std::vector<Command>> ran;
        explicit Machine(int player, int delay) : step(player, delay) {}
        void Run(const std::vector<Command>& cs)
        {
            Hash h;
            h.Int(int64_t(state));
            for (const Command& c : cs) { h.Int(c.code); h.Int(c.player); h.Int(c.args[0]); }
            state = h.Value();
            ran.push_back(cs);
        }
    };
}

TEST("lockstep: two machines run the same commands on the same ticks through a slow, jumbled link")
{
    Machine host(0, 3), guest(1, 3);
    std::deque<std::pair<int, Packet>> toGuest, toHost;      // (the update it arrives on, the packet)
    int now = 0;
    // each update each machine: its orders now (some updates), its packet sent, then as many ticks run as it can
    for (now = 0; now < 400; now++)
    {
        for (int m = 0; m < 2; m++)
        {
            Machine& me = m == 0 ? host : guest;
            std::vector<Command> orders;
            if ((now + m * 7) % 11 == 0) orders.push_back(Command{ BattleMove, 0, { m }, { now, m } });
            if (auto p = me.step.Submit(orders, me.state))
            {
                // the link: 1 to 4 updates on, so later packets can come before earlier ones
                const int arrive = now + 1 + (now * 7 + m * 3) % 4;
                (m == 0 ? toGuest : toHost).push_back({ arrive, *p });
            }
            auto& inbox = m == 0 ? toHost : toGuest;
            for (auto it = inbox.begin(); it != inbox.end();)
                if (it->first <= now) { me.step.Receive(it->second); it = inbox.erase(it); }
                else ++it;
            if (auto cs = me.step.Next()) me.Run(*cs);
        }
    }
    const size_t both = std::min(host.ran.size(), guest.ran.size());
    CHECK(both > 300);
    bool same = true;
    for (size_t i = 0; i < both; i++)
    {
        if (host.ran[i].size() != guest.ran[i].size()) { same = false; break; }
        for (size_t k = 0; k < host.ran[i].size(); k++)
            if (host.ran[i][k].player != guest.ran[i][k].player || host.ran[i][k].args != guest.ran[i][k].args) same = false;
    }
    CHECK(same);
    CHECK(!host.step.Desync().has_value());
    CHECK(!guest.step.Desync().has_value());
    // the host's commands first in a tick that has both
    bool ordered = true;
    for (const auto& cs : host.ran)
        for (size_t k = 1; k < cs.size(); k++)
            if (cs[k - 1].player > cs[k].player) ordered = false;
    CHECK(ordered);
}

TEST("lockstep: a machine that goes out of step is found")
{
    Machine host(0, 2), guest(1, 2);
    for (int now = 0; now < 60; now++)
    {
        if (now == 30) guest.state ^= 1;      // the guest's world changes on its own
        for (int m = 0; m < 2; m++)
        {
            Machine& me = m == 0 ? host : guest;
            Machine& other = m == 0 ? guest : host;
            if (auto p = me.step.Submit({}, me.state)) other.step.Receive(*p);
        }
        for (Machine* me : { &host, &guest })
            if (auto cs = me->step.Next()) me->Run(*cs);
    }
    CHECK(host.step.Desync().has_value());
    CHECK(guest.step.Desync().has_value());
}

TEST("lockstep: without the other's packet the tick waits")
{
    // each tick: the local packet first (for the tick + the delay), then the tick run if it can be
    Lockstep step(0, 2);
    CHECK(step.Submit({}, 0).has_value());    // for tick 3
    CHECK(step.Next().has_value());           // tick 1: nothing from either, before any packet could come
    CHECK(step.Submit({}, 0).has_value());    // for tick 4
    CHECK(step.Next().has_value());           // tick 2: the same
    CHECK(step.Submit({}, 0).has_value());    // for tick 5
    CHECK(!step.Submit({}, 0).has_value());   // (once a tick)
    CHECK(!step.Next().has_value());          // tick 3: the other's packet hasn't come
    step.Receive(Packet{ 3, 1, 0, 0, {} });
    CHECK(step.Next().has_value());
}

namespace
{
    int Count(const std::vector<Command>& cs, uint16_t code) { int n = 0; for (const Command& c : cs) n += c.code == code; return n; }
}

TEST("match: Original runs the clock at speed 10 with time on, ignores the slider and Advance Time")
{
    Match m({ SpeedControl::Original, PauseControl::Off, false });
    auto out = m.Process({ Command{ MapSpeed, 0, {}, { 4, 0 } }, Command{ MapAdvance, 1, {}, {} } }, 1);
    CHECK(out.empty());
    out = m.Process({ Command{ MapTime, 0, {}, { 1 } } }, 2);
    CHECK_EQ(Count(out, MapTime), 1);
    CHECK_EQ(Count(out, MapSpeed), 1);
    CHECK_EQ(out[1].args[0], 10);
}

TEST("match: Host takes the host's speed for both and ignores the other's; Either takes either's")
{
    Match host({ SpeedControl::Host, PauseControl::Off, false });
    CHECK(host.Process({ Command{ MapSpeed, 1, {}, { 6, 0 } } }, 1).empty());
    auto out = host.Process({ Command{ MapSpeed, 0, {}, { 6, 1 } } }, 2);
    CHECK_EQ(Count(out, MapSpeed), 1);
    CHECK_EQ(Count(out, MapTime), 2);       // the digits turn time on, for both players
    Match either({ SpeedControl::Either, PauseControl::Off, false });
    out = either.Process({ Command{ MapTime, 1, {}, { 0 } } }, 1);
    CHECK_EQ(Count(out, MapTime), 2);
}

TEST("match: Agreed asks the other player; accepted it's done, declined or lapsed it isn't")
{
    Match m({ SpeedControl::Agreed, PauseControl::Agreed, false });
    CHECK(m.Process({ Command{ MapSpeed, 0, {}, { 3, 0 } } }, 1).empty());
    CHECK(m.AskedOf(1).has_value());
    CHECK(!m.AskedOf(0).has_value());
    {
        // (update 299) the asker told it's asked; a question crossing it isn't asked, its asker told why
        auto asked = m.TakeNotices();
        CHECK(asked.size() == 1 && asked[0].to == 0 && asked[0].asked);
        m.Process({ Command{ MapSpeed, 1, {}, { 7, 0 } } }, 1);
        auto busy = m.TakeNotices();
        CHECK(busy.size() == 1 && busy[0].to == 1 && busy[0].busy);
        CHECK(m.AskedOf(1).has_value() && m.AskedOf(1)->value == 3);
        CHECK(!m.AskedOf(0).has_value());
    }
    CHECK(m.Process({ Command{ MatchAnswer, 0, {}, { Match::Speed, 1 } } }, 2).empty());   // (not the asker's to answer)
    auto out = m.Process({ Command{ MatchAnswer, 1, {}, { Match::Speed, 1 } } }, 3);
    CHECK_EQ(Count(out, MapSpeed), 1);
    CHECK_EQ(out[0].args[0], 3);
    auto notices = m.TakeNotices();
    CHECK(notices.size() == 1 && notices[0].to == 0 && notices[0].accepted);
    m.Process({ Command{ MapTime, 1, {}, { 0 } } }, 4);
    out = m.Process({ Command{ MatchAnswer, 0, {}, { Match::Time, 0 } } }, 5);
    CHECK(out.empty());
    CHECK(!m.TakeNotices()[0].accepted);
    m.Process({ Command{ MatchPause, 0, {}, { 1 } } }, 10);
    CHECK(!m.Paused());
    m.Process({}, 10 + Match::RequestTicks + 1);
    CHECK(!m.AskedOf(1).has_value());       // lapsed
    m.Process({ Command{ MatchPause, 1, {}, { 1 } } }, 2000);
    m.Process({ Command{ MatchAnswer, 0, {}, { Match::Pause, 1 } } }, 2001);
    CHECK(m.Paused());
}

TEST("match: Either pause and Off; other commands pass as they are")
{
    Match m({ SpeedControl::Either, PauseControl::Either, false });
    m.Process({ Command{ MatchPause, 1, {}, { 1 } } }, 1);
    CHECK(m.Paused());
    auto out = m.Process({ Command{ BattleMove, 0, { 2 }, { 10, 20 } } }, 2);
    CHECK_EQ(Count(out, BattleMove), 1);
    Match off({ SpeedControl::Either, PauseControl::Off, false });
    off.Process({ Command{ MatchPause, 0, {}, { 1 } } }, 1);
    CHECK(!off.Paused());
}

TEST("match: a player on a battle map keeps it paused: no resume, speed, clock or battle until both are back")
{
    Match m({ SpeedControl::Either, PauseControl::Either, false });
    m.Process({ Command{ MatchVisit, 0, {}, { 1 } } }, 1);
    CHECK(m.Paused());                      // (entering pauses it)
    CHECK(m.Visiting(0) && !m.Visiting(1) && m.AnyVisiting());
    auto out = m.Process({ Command{ MatchPause, 1, {}, { 0 } }, Command{ MapSpeed, 1, {}, { 5, 1 } },
                           Command{ MapTime, 1, {}, { 1 } }, Command{ MapBattle, 1, {}, { 9 } },
                           Command{ BattlePlace, 0, {}, { 3, 47, 10, 10, 20, 20 } } }, 2);
    CHECK(m.Paused());
    CHECK_EQ(int(out.size()), 1);           // only the building order goes through
    CHECK_EQ(Count(out, BattlePlace), 1);
    auto notices = m.TakeNotices();
    CHECK_EQ(int(notices.size()), 4);
    CHECK(notices[0].blocked && notices[0].to == 1);
    m.Process({ Command{ MatchVisit, 0, {}, { 0 } } }, 3);
    CHECK(!m.AnyVisiting());
    m.Process({ Command{ MatchPause, 1, {}, { 0 } } }, 4);
    CHECK(!m.Paused());
}

TEST("link: a direct connection over this machine carries messages both ways, framed")
{
    std::string error;
    auto listener = net::TcpListener::Listen(39871, error);
    CHECK(listener != nullptr);
    if (!listener) return;
    auto client = net::TcpSocket::Connect("127.0.0.1", 39871, error);
    CHECK(client != nullptr);
    if (!client) return;
    auto a = net::Link::Direct(std::move(client));
    std::unique_ptr<net::Link> b;
    uint64_t now = 0;
    for (int i = 0; i < 200 && !b; i++, now += 10)
    {
        a->Pump(now);
        if (auto s = listener->Accept()) b = net::Link::Direct(std::move(s));
    }
    CHECK(b != nullptr);
    if (!b) return;
    std::vector<uint8_t> big(300000);
    for (size_t i = 0; i < big.size(); i++) big[i] = uint8_t(i * 7);
    a->Send(5, { 1, 2, 3 });
    a->Send(6, big);
    b->Send(7, { 9 });
    std::vector<net::Message> atB, atA;
    for (int i = 0; i < 500 && (atB.size() < 2 || atA.empty()); i++, now += 10)
    {
        a->Pump(now);
        b->Pump(now);
        while (auto m = b->Receive()) atB.push_back(std::move(*m));
        while (auto m = a->Receive()) atA.push_back(std::move(*m));
    }
    CHECK_EQ(atB.size(), size_t(2));
    CHECK_EQ(atA.size(), size_t(1));
    if (atB.size() == 2) { CHECK_EQ(int(atB[0].type), 5); CHECK(atB[1].body == big); }
    CHECK(a->Ready() && b->Ready());
}

TEST("session: the host's match reaches the other player, both ready, ticks run in step, chat and leave")
{
    std::string error;
    auto listener = net::TcpListener::Listen(39872, error);
    CHECK(listener != nullptr);
    if (!listener) return;
    net::MatchSetup setup;
    setup.options = { SpeedControl::Agreed, PauseControl::Either, true };
    setup.hostHuman = 0;
    setup.seed = 777;
    setup.name = "Test match";
    setup.rules = "Tweak|Quick Cancel Timeout=5";
    setup.start.assign(250000, 0);
    for (size_t i = 0; i < setup.start.size(); i++) setup.start[i] = uint8_t(i * 13);
    auto joinLink = net::Link::Direct(net::TcpSocket::Connect("127.0.0.1", 39872, error));
    std::unique_ptr<net::Session> host, join = net::Session::Join(std::move(joinLink), { net::ProtocolVersion, "test", "Linux", "", "" });
    uint64_t now = 0;
    for (int i = 0; i < 200 && !host; i++, now += 10)
    {
        join->Pump(now);
        if (auto s = listener->Accept()) host = net::Session::Host(net::Link::Direct(std::move(s)), { net::ProtocolVersion, "test", "Linux", "", "" }, setup);
    }
    CHECK(host != nullptr);
    if (!host) return;
    // (update 287) the loops wait a millisecond a round, up to a few seconds: a busy machine's loopback (GitHub's
    // macOS runners) doesn't deliver within a fixed number of rounds that don't wait
    auto pumpBoth = [&] { host->Pump(now); join->Pump(now); std::this_thread::sleep_for(std::chrono::milliseconds(1)); };
    for (int i = 0; i < 3000 && !join->Setup(); i++, now += 10) pumpBoth();
    CHECK(join->Setup().has_value());
    if (!join->Setup()) return;
    CHECK(join->Setup()->start == setup.start);
    CHECK_EQ(join->Setup()->seed, 777u);
    CHECK(join->Setup()->options.speed == SpeedControl::Agreed);
    CHECK_EQ(join->Peer().version, std::string("test"));
    host->SendReady();
    join->SendReady();
    for (int i = 0; i < 3000 && !(host->BothReady() && join->BothReady()); i++, now += 10) pumpBoth();
    CHECK(host->BothReady() && join->BothReady());
    // ticks: each side's lockstep through the session
    Lockstep hs(0, 3), js(1, 3);
    int hostRan = 0, joinRan = 0;
    bool spoke = false;
    for (int i = 0; i < 20000 && (hostRan < 300 || joinRan < 300); i++, now += 10)
    {
        // (the host's one order, a speed, after its 50th tick)
        const bool speak = !spoke && hostRan >= 50;
        if (auto p = hs.Submit(speak ? std::vector<Command>{ Command{ MapSpeed, 0, {}, { 4, 0 } } } : std::vector<Command>{}, 0))
        {
            host->SendTick(*p);
            spoke = spoke || speak;
        }
        if (auto p = js.Submit({}, 0)) join->SendTick(*p);
        pumpBoth();
        for (auto& p : host->TakeTicks()) hs.Receive(p);
        for (auto& p : join->TakeTicks()) js.Receive(p);
        if (hostRan < 300 && hs.Next()) hostRan++;
        if (joinRan < 300 && js.Next()) joinRan++;
    }
    CHECK(hostRan == 300 && joinRan == 300);
    CHECK(!hs.Desync() && !js.Desync());
    host->SendChat("hello Martians");
    std::vector<std::string> said;
    for (int i = 0; i < 3000 && said.empty(); i++, now += 10) { pumpBoth(); said = join->TakeChat(); }
    CHECK(said.size() == 1 && said[0] == "hello Martians");
    join->Leave("done");
    for (int i = 0; i < 3000 && host->GetState() != net::Session::State::Ended; i++, now += 10) { host->Pump(now); std::this_thread::sleep_for(std::chrono::milliseconds(1)); }
    CHECK(host->GetState() == net::Session::State::Ended);
    CHECK_EQ(host->Ended(), std::string("done"));
}

TEST("session: (round 624) a password: the match only for the right answer, never the password itself on the wire")
{
    // SHA-256's known answers (FIPS 180-4's examples)
    auto hex = [](const std::array<uint8_t, 32>& h) { std::string s; char b[3]; for (uint8_t v : h) { std::snprintf(b, 3, "%02x", v); s += b; } return s; };
    CHECK_EQ(hex(Sha256("abc")), std::string("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    CHECK_EQ(hex(Sha256("")), std::string("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    CHECK_EQ(hex(Sha256("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq")), std::string("248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));
    // the answer depends on the challenge, so one heard is no use against another
    CHECK(net::Session::PasswordAnswer("aaaa", "secret") != net::Session::PasswordAnswer("bbbb", "secret"));
    CHECK(net::Session::PasswordAnswer("aaaa", "secret") != net::Session::PasswordAnswer("aaaa", "Secret"));
    struct Try { const char* host; const char* join; bool gets; const char* why; };
    const Try tries[] = { { "secret", "secret", true, "" }, { "secret", "wrong", false, "the password is wrong" },
                          { "secret", "", false, "this match needs a password" }, { "", "anything", true, "" }, { "", "", true, "" } };
    uint16_t port = 39880;
    for (const Try& t : tries)
    {
        std::string error;
        auto listener = net::TcpListener::Listen(port, error);
        CHECK(listener != nullptr);
        if (!listener) return;
        net::MatchSetup setup;
        setup.name = "Password match";
        setup.start.assign(100, 7);
        auto joinLink = net::Link::Direct(net::TcpSocket::Connect("127.0.0.1", port, error));
        port++;
        std::unique_ptr<net::Session> host, join = net::Session::Join(std::move(joinLink), { net::ProtocolVersion, "test", "Linux", "", "" }, t.join);
        uint64_t now = 0;
        for (int i = 0; i < 200 && !host; i++, now += 10)
        {
            join->Pump(now);
            if (auto s = listener->Accept()) host = net::Session::Host(net::Link::Direct(std::move(s)), { net::ProtocolVersion, "test", "Linux", "", "" }, setup, t.host);
        }
        CHECK(host != nullptr);
        if (!host) return;
        CHECK_EQ(host->Peer().challenge, std::string());
        for (int i = 0; i < 3000 && !join->Setup() && join->GetState() != net::Session::State::Ended; i++, now += 10)
        {
            host->Pump(now);
            join->Pump(now);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        CHECK_EQ(join->Setup().has_value(), t.gets);
        CHECK_EQ(join->Peer().challenge.size(), size_t(16));
        if (!t.gets)
        {
            CHECK(join->GetState() == net::Session::State::Ended);
            CHECK_EQ(join->Ended(), std::string(t.why));
            CHECK(host->Refused());
        }
        else CHECK(!host->Refused());
    }
}

TEST("match: (round 609) the sides' balance kept in the briefings byte; an older byte reads as the original")
{
    for (int sides = 0; sides < SidesCount; ++sides)
        for (bool skip : { false, true })
        {
            MatchOptions o;
            o.sides = sides;
            o.skipBriefings = skip;
            std::vector<uint8_t> bytes;
            o.Write(bytes);
            size_t pos = 0;
            auto back = MatchOptions::Read(bytes, pos);
            CHECK(back.has_value());
            CHECK(back->sides == sides);
            CHECK(back->skipBriefings == skip);
            CHECK(pos == bytes.size());
        }
    MatchOptions o;
    std::vector<uint8_t> bytes;
    o.Write(bytes);
    bytes[2] = 1;                       // a match from before: skip briefings, nothing else
    size_t pos = 0;
    auto back = MatchOptions::Read(bytes, pos);
    CHECK(back.has_value() && back->sides == 0 && back->skipBriefings);
    bytes[2] = uint8_t(SidesCount << 1);    // past the presets: refused
    pos = 0;
    CHECK(!MatchOptions::Read(bytes, pos).has_value());
    CHECK(EdgeOf(0).faction < 0 && EdgeOf(1).faction < 0);
    CHECK(EdgeOf(2).faction == 0 && EdgeOf(4).amount > 0.29);
    CHECK(EdgeOf(6).faction == 1 && EdgeOf(6).amount > 0.19);
}
