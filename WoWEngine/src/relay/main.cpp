// wowrelay: the network game's relay server (docs/NETWORK.md "Connecting: direct and relayed"; README-RELAY.txt).
// Both players connect out to it, so neither forwards a port on their router. A host registers its game and is
// given a short code; the other player joins with the code (or picks the game from the list); from then on the
// relay passes each player's messages to the other unchanged. It runs no game logic and never looks inside them.
//
//   wowrelay [--port 29899] [--max-clients 512]
//
// One thread, non-blocking sockets (src/net), a loop every few milliseconds. A client that sends nothing for 15
// seconds (the engine sends a keep-alive each second) is dropped, and its partner told.
#include "net/Link.h"
#include "net/Socket.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <vector>

using namespace wow::net;

namespace
{
    uint64_t NowMs()
    {
        return uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
    }

    struct Client
    {
        std::unique_ptr<TcpSocket> socket;
        std::string address;
        enum class State { New, Hosting, Paired } state = State::New;
        std::string code, description;
        int partner = -1;           // the paired client's id
        uint64_t heard = 0;
        bool drop = false;
    };

    std::string MakeCode(std::mt19937& rng, const std::map<int, Client>& clients)
    {
        // letters and digits that can't be mistaken for each other read aloud or written down
        static const char Alphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
        for (;;)
        {
            std::string code;
            for (int i = 0; i < 4; i++) code += Alphabet[rng() % (sizeof Alphabet - 1)];
            bool used = false;
            for (const auto& [id, c] : clients) used = used || c.code == code;
            if (!used) return code;
        }
    }

    void Send(Client& c, uint8_t type, const std::vector<uint8_t>& body)
    {
        std::vector<uint8_t> frame;
        WriteFrame(frame, type, body);
        c.socket->Send(frame.data(), frame.size());
    }
    void SendText(Client& c, uint8_t type, const std::string& text) { Send(c, type, std::vector<uint8_t>(text.begin(), text.end())); }
}

int main(int argc, char** argv)
{
    uint16_t port = 29899;
    size_t maxClients = 512;
    for (int i = 1; i < argc; i++)
    {
        const std::string a = argv[i];
        if (a == "--port" && i + 1 < argc) port = uint16_t(std::atoi(argv[++i]));
        else if (a == "--max-clients" && i + 1 < argc) maxClients = size_t(std::atoi(argv[++i]));
        else { std::printf("usage: wowrelay [--port 29899] [--max-clients 512]\n"); return 1; }
    }
    std::string error;
    auto listener = TcpListener::Listen(port, error);
    if (!listener) { std::printf("wowrelay: %s\n", error.c_str()); return 1; }
    std::printf("wowrelay: listening on port %u\n", unsigned(port));
    std::fflush(stdout);

    std::mt19937 rng(std::random_device{}());
    std::map<int, Client> clients;
    int nextId = 1;
    constexpr uint64_t Silence = 15000;
    constexpr size_t MaxBacklog = 16u << 20;    // a client that won't take what's sent to it is dropped

    for (;;)
    {
        const uint64_t now = NowMs();
        while (auto s = listener->Accept())
        {
            if (clients.size() >= maxClients) continue;     // (closed as it goes)
            Client c;
            c.address = s->PeerAddress();
            c.socket = std::move(s);
            c.heard = now;
            std::printf("wowrelay: %s connected\n", c.address.c_str());
            clients.emplace(nextId++, std::move(c));
        }
        for (auto& [id, c] : clients)
        {
            c.socket->Pump();
            if (c.socket->Closed()) { c.drop = true; continue; }
            if (c.socket->Received().size() > MaxBacklog) { c.drop = true; continue; }
            bool bad = false;
            while (auto m = TakeFrame(*c.socket, bad))
            {
                c.heard = now;
                if (c.state == Client::State::Paired)
                {
                    auto p = clients.find(c.partner);
                    if (p != clients.end() && m->type != KeepAlive) Send(p->second, m->type, m->body);
                    continue;
                }
                if (m->type == KeepAlive) continue;
                if (m->type == RelayHost && c.state == Client::State::New)
                {
                    c.state = Client::State::Hosting;
                    c.code = MakeCode(rng, clients);
                    c.description.assign(m->body.begin(), m->body.end());
                    if (c.description.size() > 200) c.description.resize(200);
                    SendText(c, RelayCode, c.code);
                    std::printf("wowrelay: %s hosts %s \"%s\"\n", c.address.c_str(), c.code.c_str(), c.description.c_str());
                }
                else if (m->type == RelayJoin && c.state == Client::State::New)
                {
                    std::string code(m->body.begin(), m->body.end());
                    for (char& ch : code) if (ch >= 'a' && ch <= 'z') ch = char(ch - 'a' + 'A');
                    int host = -1;
                    for (auto& [hid, h] : clients)
                        if (hid != id && h.state == Client::State::Hosting && h.code == code && !h.drop) host = hid;
                    if (host < 0) { SendText(c, RelayError, "No game with that code is waiting."); continue; }
                    Client& h = clients[host];
                    h.state = c.state = Client::State::Paired;
                    h.partner = id;
                    c.partner = host;
                    Send(h, RelayPaired, {});
                    Send(c, RelayPaired, {});
                    std::printf("wowrelay: %s joined %s\n", c.address.c_str(), h.code.c_str());
                }
                else if (m->type == RelayList)
                {
                    std::vector<uint8_t> body;
                    std::vector<const Client*> open;
                    for (const auto& [hid, h] : clients)
                        if (h.state == Client::State::Hosting && !h.drop) open.push_back(&h);
                    if (open.size() > 100) open.resize(100);
                    body.push_back(uint8_t(open.size()));
                    body.push_back(uint8_t(open.size() >> 8));
                    auto str = [&](const std::string& s) {
                        body.push_back(uint8_t(s.size()));
                        body.push_back(uint8_t(s.size() >> 8));
                        body.insert(body.end(), s.begin(), s.end());
                    };
                    for (const Client* h : open) { str(h->code); str(h->description); }
                    Send(c, RelayGames, body);
                }
                else { SendText(c, RelayError, "The relay didn't understand that."); c.drop = true; }
            }
            if (bad) c.drop = true;
            if (now - c.heard > Silence) c.drop = true;
        }
        // the dropped: their partners told, then gone
        for (auto it = clients.begin(); it != clients.end();)
        {
            if (!it->second.drop) { ++it; continue; }
            std::printf("wowrelay: %s gone\n", it->second.address.c_str());
            if (auto p = clients.find(it->second.partner); p != clients.end())
            {
                SendText(p->second, RelayError, "The other player left.");
                p->second.socket->Pump();
                p->second.drop = true;
                p->second.partner = -1;
            }
            it = clients.erase(it);
        }
        for (auto& [id, c] : clients) c.socket->Pump();
        std::fflush(stdout);
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
    }
}
