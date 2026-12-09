// A network match's session (docs/NETWORK.md Phase 3): the messages the two engines exchange over a Link, from
// the hello to the leave. The host sends the match: its options, its side, the seed and the start file's bytes, so
// both games are built from the same bytes (the original loaded each side's own start file and sent nothing); then
// each says it's ready, and from then on the tick packets (game::Packet) go each way, with chat beside them.
#pragma once
#include "game/Lockstep.h"
#include "game/Match.h"
#include "net/Link.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace wow::net
{
    constexpr uint16_t ProtocolVersion = 5;     // (5: round 624, the host's challenge and the password's answer)
    // (4: round 424, the hello carries the games' data fingerprint)
    // (2: update 283, the stages and the resync; 3: update 284, the custom campaign)

    enum SessionType : uint8_t
    {
        MsgHello = 1,       // protocol u16, engine version, system (strings)
        MsgSetup = 2,       // the host's MatchSetup
        MsgReady = 3,       // the game's built and waiting for the first tick
        MsgTick = 4,        // u32 the stage (below), then a game::Packet
        MsgChat = 5,        // text
        MsgLeave = 6,       // the player is leaving; text why
        MsgBattleReady = 7, // ready for the next stage (u32 its number): through the briefing, the battle may start;
                            // through the debriefing, the war map goes on. A stage is a run of ticks on one map, each
                            // with a lockstep of its own counted from 1 (update 282)
        MsgResync = 8,      // (update 283) the host's war map after the games went out of step: u32 the stage both go
                            // on from, the war map as a save (its length, u32, then its bytes), the broken bridges
        MsgResyncAsk = 9,   // (update 283) the joining player's game found them out of step: u32 the stage
        MsgPassword = 10,   // (round 624) the joining player's answer to the host's challenge: SHA-256 of the challenge
                            // and the password (32 bytes), or nothing when no password was given
    };

    struct Hello
    {
        uint16_t protocol = ProtocolVersion;
        std::string version;        // the engine's (Version.h)
        std::string system;         // "Windows", "Linux", "macOS" and the build
        std::string data;           // (round 424) FrontEnd::DataFingerprint: the update, the tables, mods, packs
        std::string challenge;      // (round 624) the host's: 16 random bytes, new each match; the joining player's empty
    };

    // Everything the joining player's game is built from, so the two games start alike
    struct MatchSetup
    {
        game::MatchOptions options;
        uint8_t hostHuman = 1;          // the host's side: 1 the Humans, 0 the Martians
        uint32_t seed = 1;              // random::StartMatch
        uint16_t gameFrequency = 30;
        uint32_t campaignWord = 0;      // the campaign's kind and flags (core/Campaign.h)
        std::string name;               // the campaign's name, for both players' saves
        std::string customFile;         // (update 284) a custom campaign's definition file, for its own files where installed
        std::string rules;              // the game-changing settings, "section|key=value" lines (NETWORK.md N0.4)
        std::vector<uint8_t> start;     // the start file or save, whole

        void Write(std::vector<uint8_t>& out) const;
        static std::optional<MatchSetup> Read(const std::vector<uint8_t>& data);
    };

    class Session
    {
    public:
        enum class State { Connecting, Handshake, Setup, Ready, Playing, Ended };

        // The host: over the link (direct, accepted; or relayed and paired), with the match to send
        // (round 624, TASKLIST N5) with a password, the match is sent only to a player who answers the challenge with it
        static std::unique_ptr<Session> Host(std::unique_ptr<Link> link, Hello mine, MatchSetup setup, std::string password = {});
        // The joining player: over the link, waiting for the host's match (the password, if the host asks for one)
        static std::unique_ptr<Session> Join(std::unique_ptr<Link> link, Hello mine, std::string password = {});
        // (round 624) the answer to a challenge: what goes over the network in place of the password
        static std::vector<uint8_t> PasswordAnswer(const std::string& challenge, const std::string& password);

        void Pump(uint64_t nowMs);
        State GetState() const { return state; }
        bool IsHost() const { return host; }
        const Hello& Peer() const { return peer; }
        // the match (the host's own; the joining player's once it has come)
        const std::optional<MatchSetup>& Setup() const { return setup; }
        // the joining player's game is built: say so (the host's too)
        void SendReady();
        // both ready: the game starts (from here, ticks)
        bool BothReady() const { return readySent && readyHeard; }
        bool PeerReady() const { return readyHeard; }
        void SendTick(const game::Packet& p, uint32_t stage = 1);
        // the stage's packets come in; an earlier stage's (sent ahead of its end) are dropped, a later one's kept
        std::vector<game::Packet> TakeTicks(uint32_t stage = 1);
        void SendChat(const std::string& text);
        std::vector<std::string> TakeChat() { return std::exchange(chat, {}); }
        void SendBattleReady(uint32_t tick);
        // the highest stage the other player is ready for (0 none yet)
        uint32_t PeerStage() const { return battleReady; }
        void Leave(const std::string& why);
        struct Resync { uint32_t stage = 0; std::vector<uint8_t> save; std::string bridges; };
        void SendResync(const Resync& r);
        std::optional<Resync> TakeResync() { return std::exchange(resync, std::nullopt); }
        void SendResyncAsk(uint32_t stage);
        std::optional<uint32_t> TakeResyncAsk() { return std::exchange(resyncAsk, std::nullopt); }

        // why it ended (the other player left, the connection was lost, the versions differ)
        const std::string& Ended() const { return ended; }
        // (round 624) the host turned the player away for the password (the host may go on waiting for another)
        bool Refused() const { return refused; }
        uint64_t Silence(uint64_t nowMs) const { return link ? link->Silence(nowMs) : 0; }
        Link* GetLink() { return link.get(); }

    private:
        std::unique_ptr<Link> link;
        bool host = false;
        State state = State::Connecting;
        Hello mine, peer;
        std::optional<MatchSetup> setup;
        bool helloSent = false, readySent = false, readyHeard = false;
        std::string password;           // (round 624) kept only here, for the match's handshake
        bool helloHeard = false, setupSent = false, refused = false;
        void SendSetup();
        std::vector<std::pair<uint32_t, game::Packet>> ticks;
        std::vector<std::string> chat;
        uint32_t battleReady = 0;
        std::optional<Resync> resync;
        std::optional<uint32_t> resyncAsk;
        std::string ended;
        void End(const std::string& why);
    };
}
