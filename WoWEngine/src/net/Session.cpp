#include "net/Session.h"

#include "core/Sha256.h"

#include <algorithm>
#include <random>
#include <span>

namespace wow::net
{
    namespace
    {
        void PutU(std::vector<uint8_t>& out, uint64_t v, int bytes) { for (int b = 0; b < bytes; b++) out.push_back(uint8_t(v >> (8 * b))); }
        void PutStr(std::vector<uint8_t>& out, const std::string& s)
        {
            PutU(out, s.size(), 4);
            out.insert(out.end(), s.begin(), s.end());
        }
        struct Reader
        {
            const std::vector<uint8_t>& d;
            size_t pos = 0;
            bool ok = true;
            uint64_t U(int bytes)
            {
                if (pos + size_t(bytes) > d.size()) { ok = false; return 0; }
                uint64_t v = 0;
                for (int b = 0; b < bytes; b++) v |= uint64_t(d[pos + size_t(b)]) << (8 * b);
                pos += size_t(bytes);
                return v;
            }
            std::string Str()
            {
                const size_t n = size_t(U(4));
                if (!ok || pos + n > d.size() || n > MaxMessage) { ok = false; return {}; }
                std::string s(d.begin() + std::ptrdiff_t(pos), d.begin() + std::ptrdiff_t(pos + n));
                pos += n;
                return s;
            }
        };
    }

    void MatchSetup::Write(std::vector<uint8_t>& out) const
    {
        options.Write(out);
        PutU(out, hostHuman, 1);
        PutU(out, seed, 4);
        PutU(out, gameFrequency, 2);
        PutU(out, campaignWord, 4);
        PutStr(out, name);
        PutStr(out, customFile);
        PutStr(out, rules);
        PutStr(out, std::string(start.begin(), start.end()));
    }

    std::optional<MatchSetup> MatchSetup::Read(const std::vector<uint8_t>& data)
    {
        MatchSetup s;
        size_t pos = 0;
        auto o = game::MatchOptions::Read(data, pos);
        if (!o) return std::nullopt;
        s.options = *o;
        Reader r{ data, pos };
        s.hostHuman = uint8_t(r.U(1));
        s.seed = uint32_t(r.U(4));
        s.gameFrequency = uint16_t(r.U(2));
        s.campaignWord = uint32_t(r.U(4));
        s.name = r.Str();
        s.customFile = r.Str();
        s.rules = r.Str();
        const std::string start = r.Str();
        if (!r.ok || r.pos != data.size() || s.hostHuman > 1 || s.gameFrequency == 0) return std::nullopt;
        s.start.assign(start.begin(), start.end());
        return s;
    }

    std::unique_ptr<Session> Session::Host(std::unique_ptr<Link> link, Hello mine, MatchSetup setup, std::string password)
    {
        auto s = std::unique_ptr<Session>(new Session());
        s->link = std::move(link);
        s->host = true;
        s->mine = std::move(mine);
        s->setup = std::move(setup);
        s->password = std::move(password);
        // (round 624) a new challenge for each player who connects, so an answer heard once is no use again
        std::random_device rd;
        s->mine.challenge.clear();
        for (int i = 0; i < 16; i++) s->mine.challenge.push_back(char(rd() & 0xFF));
        return s;
    }

    std::unique_ptr<Session> Session::Join(std::unique_ptr<Link> link, Hello mine, std::string password)
    {
        auto s = std::unique_ptr<Session>(new Session());
        s->link = std::move(link);
        s->mine = std::move(mine);
        s->mine.challenge.clear();
        s->password = std::move(password);
        return s;
    }

    std::vector<uint8_t> Session::PasswordAnswer(const std::string& challenge, const std::string& password)
    {
        std::vector<uint8_t> text(challenge.begin(), challenge.end());
        text.insert(text.end(), password.begin(), password.end());
        const auto h = Sha256(text);
        return std::vector<uint8_t>(h.begin(), h.end());
    }

    void Session::SendSetup()
    {
        if (setupSent || !setup) return;
        std::vector<uint8_t> body;
        setup->Write(body);
        link->Send(MsgSetup, body);
        setupSent = true;
        state = State::Setup;
    }

    void Session::End(const std::string& why)
    {
        if (state == State::Ended) return;
        state = State::Ended;
        ended = why;
    }

    void Session::Leave(const std::string& why)
    {
        if (link && state != State::Ended) { link->Send(MsgLeave, std::vector<uint8_t>(why.begin(), why.end())); link->Pump(0); }
        End(why);
    }

    void Session::Pump(uint64_t nowMs)
    {
        if (!link || state == State::Ended) return;
        link->Pump(nowMs);
        if (link->Closed())
        {
            // (update 307) a player leaving sends why and closes at once, and the close can come as a reset ("Connection
            // reset by peer") on the heels of the message: the message, if it came, says it, else the close
            while (auto m = link->Receive())
                if (m->type == MsgLeave) { End(m->body.empty() ? "the other player left" : std::string(m->body.begin(), m->body.end())); return; }
            End(link->Error().empty() ? "the connection was lost" : link->Error());
            return;
        }
        if (!link->Ready()) return;
        if (!helloSent)
        {
            std::vector<uint8_t> body;
            PutU(body, mine.protocol, 2);
            PutStr(body, mine.version);
            PutStr(body, mine.system);
            PutStr(body, mine.data);
            PutStr(body, mine.challenge);
            link->Send(MsgHello, body);
            helloSent = true;
            state = State::Handshake;
        }
        while (auto m = link->Receive())
        {
            switch (m->type)
            {
            case MsgHello:
            {
                Reader r{ m->body };
                peer.protocol = uint16_t(r.U(2));
                peer.version = r.Str();
                peer.system = r.Str();
                if (!r.ok) { End("the other engine's hello couldn't be read"); return; }
                if (peer.protocol != ProtocolVersion)
                {
                    Leave("the two engines don't speak the same version (" + mine.version + " and " + peer.version + ")");
                    return;
                }
                peer.data = r.Str();
                if (!r.ok) { End("the other engine's hello couldn't be read"); return; }
                if (peer.data != mine.data)
                {
                    // (round 424) which part differs, so the players know what to line up
                    auto part = [](const std::string& d, const char* key) {
                        const size_t at = d.find(std::string(key) + "=");
                        if (at == std::string::npos) return std::string();
                        return d.substr(at, d.find(' ', at) - at);
                    };
                    static const std::pair<const char*, const char*> Parts[] = {
                        { "update", "the engine's update" }, { "obj", "the unit tables (OBJ.ojd)" }, { "ai", "the computer player's tables (AI.ojd)" },
                        { "folders", "the mods or loose folders in use" }, { "models", "the texture packs' models" } };
                    std::string which;
                    for (const auto& [key, what] : Parts)
                        if (part(mine.data, key) != part(peer.data, key)) which += (which.empty() ? "" : ", ") + std::string(what);
                    Leave("the two games differ (" + (which.empty() ? std::string("their data") : which) + "): both need the same release, mods and texture packs");
                    return;
                }
                peer.challenge = r.Str();
                if (!r.ok) { End("the other engine's hello couldn't be read"); return; }
                helloHeard = true;
                // (round 624) the host's match goes at once when it has no password; else when the answer has come
                if (host && password.empty()) SendSetup();
                // the joining player answers the host's challenge (with nothing when no password was typed)
                if (!host) link->Send(MsgPassword, password.empty() ? std::vector<uint8_t>{} : PasswordAnswer(peer.challenge, password));
                break;
            }
            case MsgPassword:
                if (!host || password.empty() || !helloHeard || setupSent) break;
                if (m->body.empty()) { refused = true; Leave("this match needs a password"); return; }
                if (m->body != PasswordAnswer(mine.challenge, password)) { refused = true; Leave("the password is wrong"); return; }
                SendSetup();
                break;
            case MsgSetup:
                if (host) break;
                setup = MatchSetup::Read(m->body);
                if (!setup) { Leave("the host's match couldn't be read"); return; }
                state = State::Setup;
                break;
            case MsgReady: readyHeard = true; break;
            case MsgTick:
            {
                Reader r{ m->body };
                const uint32_t stage = uint32_t(r.U(4));
                auto p = r.ok ? game::Packet::Read(std::span<const uint8_t>(m->body).subspan(4)) : std::nullopt;
                if (p) ticks.emplace_back(stage, std::move(*p));
                else { Leave("a tick from the other engine couldn't be read"); return; }
                break;
            }
            case MsgChat: chat.emplace_back(m->body.begin(), m->body.end()); break;
            case MsgBattleReady: { Reader r{ m->body }; battleReady = std::max(battleReady, uint32_t(r.U(4))); break; }
            case MsgResync:
            {
                Reader r{ m->body };
                Resync x;
                x.stage = uint32_t(r.U(4));
                const size_t n = size_t(r.U(4));
                if (!r.ok || r.pos + n > m->body.size()) { Leave("the host's game couldn't be read"); return; }
                x.save.assign(m->body.begin() + std::ptrdiff_t(r.pos), m->body.begin() + std::ptrdiff_t(r.pos + n));
                x.bridges.assign(m->body.begin() + std::ptrdiff_t(r.pos + n), m->body.end());
                resync = std::move(x);
                break;
            }
            case MsgResyncAsk: { Reader r{ m->body }; resyncAsk = uint32_t(r.U(4)); break; }
            case MsgLeave: End(m->body.empty() ? "the other player left" : std::string(m->body.begin(), m->body.end())); return;
            default: break;
            }
        }
        if (BothReady()) state = State::Playing;
        else if (readySent) state = State::Ready;
    }

    void Session::SendReady()
    {
        if (!link || readySent) return;
        link->Send(MsgReady, {});
        readySent = true;
    }

    void Session::SendTick(const game::Packet& p, uint32_t stage)
    {
        std::vector<uint8_t> body;
        PutU(body, stage, 4);
        p.Write(body);
        link->Send(MsgTick, body);
    }

    std::vector<game::Packet> Session::TakeTicks(uint32_t stage)
    {
        std::vector<game::Packet> out;
        std::vector<std::pair<uint32_t, game::Packet>> later;
        for (auto& [s, p] : ticks)
            if (s == stage) out.push_back(std::move(p));
            else if (s > stage) later.emplace_back(s, std::move(p));
        ticks = std::move(later);
        return out;
    }

    void Session::SendChat(const std::string& text)
    {
        link->Send(MsgChat, std::vector<uint8_t>(text.begin(), text.end()));
    }

    void Session::SendResync(const Resync& x)
    {
        std::vector<uint8_t> body;
        PutU(body, x.stage, 4);
        PutU(body, x.save.size(), 4);
        body.insert(body.end(), x.save.begin(), x.save.end());
        body.insert(body.end(), x.bridges.begin(), x.bridges.end());
        link->Send(MsgResync, body);
    }

    void Session::SendResyncAsk(uint32_t stage)
    {
        std::vector<uint8_t> body;
        PutU(body, stage, 4);
        link->Send(MsgResyncAsk, body);
    }

    void Session::SendBattleReady(uint32_t tick)
    {
        std::vector<uint8_t> body;
        PutU(body, tick, 4);
        link->Send(MsgBattleReady, body);
    }
}
