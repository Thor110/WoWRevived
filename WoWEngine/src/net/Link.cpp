#include "net/Link.h"
#include <algorithm>

namespace wow::net
{
    void WriteFrame(std::vector<uint8_t>& out, uint8_t type, const std::vector<uint8_t>& body)
    {
        const uint32_t n = uint32_t(body.size() + 1);
        for (int b = 0; b < 4; b++) out.push_back(uint8_t(n >> (8 * b)));
        out.push_back(type);
        out.insert(out.end(), body.begin(), body.end());
    }

    std::optional<Message> ReadFrame(std::vector<uint8_t>& buffer, bool& error)
    {
        if (buffer.size() < 5) return std::nullopt;
        const uint32_t n = uint32_t(buffer[0]) | uint32_t(buffer[1]) << 8 | uint32_t(buffer[2]) << 16 | uint32_t(buffer[3]) << 24;
        if (n == 0 || n > MaxMessage) { error = true; return std::nullopt; }
        if (buffer.size() < 4 + size_t(n)) return std::nullopt;
        Message m;
        m.type = buffer[4];
        m.body.assign(buffer.begin() + 5, buffer.begin() + 4 + std::ptrdiff_t(n));
        buffer.erase(buffer.begin(), buffer.begin() + 4 + std::ptrdiff_t(n));
        return m;
    }

    std::optional<Message> TakeFrame(TcpSocket& socket, bool& error)
    {
        const std::vector<uint8_t>& in = socket.Received();
        if (in.size() < 5) return std::nullopt;
        std::vector<uint8_t> copy(in.begin(), in.begin() + std::ptrdiff_t(std::min<size_t>(in.size(), 4 + size_t(MaxMessage))));
        const size_t before = copy.size();
        auto m = ReadFrame(copy, error);
        if (m) socket.Consume(before - copy.size());
        return m;
    }

    std::unique_ptr<Link> Link::Direct(std::unique_ptr<TcpSocket> s)
    {
        auto l = std::unique_ptr<Link>(new Link());
        l->socket = std::move(s);
        l->ready = true;
        return l;
    }

    std::unique_ptr<Link> Link::ViaRelayHost(std::unique_ptr<TcpSocket> s, const std::string& description)
    {
        auto l = std::unique_ptr<Link>(new Link());
        l->socket = std::move(s);
        l->relayed = true;
        WriteFrame(l->pendingHello, RelayHost, std::vector<uint8_t>(description.begin(), description.end()));
        return l;
    }

    std::unique_ptr<Link> Link::ViaRelayJoin(std::unique_ptr<TcpSocket> s, const std::string& c)
    {
        auto l = std::unique_ptr<Link>(new Link());
        l->socket = std::move(s);
        l->relayed = true;
        WriteFrame(l->pendingHello, RelayJoin, std::vector<uint8_t>(c.begin(), c.end()));
        return l;
    }

    void Link::Send(uint8_t type, const std::vector<uint8_t>& body)
    {
        std::vector<uint8_t> frame;
        WriteFrame(frame, type, body);
        socket->Send(frame.data(), frame.size());
    }

    void Link::Pump(uint64_t nowMs)
    {
        if (!started) { heard = sentAt = nowMs; started = true; }
        socket->Pump();
        if (socket->Connecting()) return;
        if (!pendingHello.empty() && !Closed())
        {
            socket->Send(pendingHello.data(), pendingHello.size());
            pendingHello.clear();
        }
        bool bad = false;
        while (auto m = TakeFrame(*socket, bad))
        {
            heard = nowMs;
            switch (m->type)
            {
            case KeepAlive: break;
            case RelayCode: code.assign(m->body.begin(), m->body.end()); break;
            case RelayPaired: ready = true; break;
            case RelayError: error.assign(m->body.begin(), m->body.end()); closed = true; break;
            default: inbox.push_back(std::move(*m)); break;
            }
        }
        if (bad) { error = "a message too large came"; closed = true; }
        // (what came before a close is read first: a relay's last word is why it closed)
        if (Closed()) return;
        if (nowMs - sentAt >= 1000)
        {
            Send(KeepAlive, {});
            sentAt = nowMs;
        }
        socket->Pump();
    }

    std::optional<Message> Link::Receive()
    {
        if (inbox.empty()) return std::nullopt;
        Message m = std::move(inbox.front());
        inbox.erase(inbox.begin());
        return m;
    }
}
