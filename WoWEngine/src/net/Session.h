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
    constexpr uint16_t ProtocolVersion = 1;

    enum SessionType : uint8_t
    {
        MsgHello = 1,       // protocol u16, engine version, system (strings)
        MsgSetup = 2,       // the host's MatchSetup
        MsgReady = 3,       // the game's built and waiting for the first tick
        MsgTick = 4,        // a game::Packet
        MsgChat = 5,        // text
        MsgLeave = 6,       // the player is leaving; text why
        MsgBattleReady = 7, // (Phase 6) through the briefing: the battle may start; u32 the war map's tick
    };

    struct Hello
    {
        uint16_t protocol = ProtocolVersion;
        std::string version;        // the engine's (Version.h)
        std::string system;         // "Windows", "Linux", "macOS" and the build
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
        static std::unique_ptr<Session> Host(std::unique_ptr<Link> link, Hello mine, MatchSetup setup);
        // The joining player: over the link, waiting for the host's match
        static std::unique_ptr<Session> Join(std::unique_ptr<Link> link, Hello mine);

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
        void SendTick(const game::Packet& p);
        std::vector<game::Packet> TakeTicks() { return std::exchange(ticks, {}); }
        void SendChat(const std::string& text);
        std::vector<std::string> TakeChat() { return std::exchange(chat, {}); }
        void SendBattleReady(uint32_t tick);
        std::optional<uint32_t> TakeBattleReady() { return std::exchange(battleReady, std::nullopt); }
        void Leave(const std::string& why);

        // why it ended (the other player left, the connection was lost, the versions differ)
        const std::string& Ended() const { return ended; }
        uint64_t Silence(uint64_t nowMs) const { return link ? link->Silence(nowMs) : 0; }
        Link* GetLink() { return link.get(); }

    private:
        std::unique_ptr<Link> link;
        bool host = false;
        State state = State::Connecting;
        Hello mine, peer;
        std::optional<MatchSetup> setup;
        bool helloSent = false, readySent = false, readyHeard = false;
        std::vector<game::Packet> ticks;
        std::vector<std::string> chat;
        std::optional<uint32_t> battleReady;
        std::string ended;
        void End(const std::string& why);
    };
}
