#include "core/Flac.h"

#include "../third_party/dr_flac.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

namespace wow::flac
{
    namespace
    {
        constexpr int BlockSize = 4096;

        class BitWriter
        {
        public:
            std::vector<uint8_t> bytes;
            void Put(uint64_t value, int bits)
            {
                while (bits > 0)
                {
                    const int take = std::min(bits, 32);
                    bits -= take;
                    const uint64_t part = (value >> bits) & ((1ull << take) - 1);
                    acc = (acc << take) | part;
                    count += take;
                    while (count >= 8) { count -= 8; bytes.push_back(uint8_t(acc >> count)); }
                    acc &= (1ull << count) - 1;
                }
            }
            void PutSigned(int64_t value, int bits) { Put(uint64_t(value) & ((1ull << bits) - 1), bits); }
            void Unary(uint32_t zeros)
            {
                while (zeros >= 32) { Put(0, 32); zeros -= 32; }
                Put(1, int(zeros) + 1);
            }
            void Align() { if (count != 0) Put(0, 8 - count); }
        private:
            uint64_t acc = 0;
            int count = 0;
        };

        uint8_t Crc8(const uint8_t* p, size_t n)
        {
            uint8_t crc = 0;
            for (size_t i = 0; i < n; i++)
            {
                crc ^= p[i];
                for (int b = 0; b < 8; b++) crc = uint8_t((crc & 0x80) ? (crc << 1) ^ 0x07 : crc << 1);
            }
            return crc;
        }

        uint16_t Crc16(const uint8_t* p, size_t n)
        {
            uint16_t crc = 0;
            for (size_t i = 0; i < n; i++)
            {
                crc ^= uint16_t(p[i] << 8);
                for (int b = 0; b < 8; b++) crc = uint16_t((crc & 0x8000) ? (crc << 1) ^ 0x8005 : crc << 1);
            }
            return crc;
        }

        uint32_t Zigzag(int32_t v) { return (uint32_t(v) << 1) ^ uint32_t(v >> 31); }

        // the residual of the fixed predictor of an order (the FLAC format's own five)
        void Residual(const int32_t* x, int n, int order, std::vector<int32_t>& out)
        {
            out.resize(size_t(n));
            for (int i = order; i < n; i++)
            {
                int64_t r = x[i];
                switch (order)
                {
                case 1: r = int64_t(x[i]) - x[i - 1]; break;
                case 2: r = int64_t(x[i]) - 2ll * x[i - 1] + x[i - 2]; break;
                case 3: r = int64_t(x[i]) - 3ll * x[i - 1] + 3ll * x[i - 2] - x[i - 3]; break;
                case 4: r = int64_t(x[i]) - 4ll * x[i - 1] + 6ll * x[i - 2] - 4ll * x[i - 3] + x[i - 4]; break;
                default: break;
                }
                out[size_t(i)] = int32_t(r);
            }
        }

        struct RicePlan { int order = 0; std::vector<int> params; uint64_t bits = std::numeric_limits<uint64_t>::max(); bool wide = false; };

        // the partition order and each partition's parameter packing the residual (from `order` on) smallest
        // the partition order and each partition's parameter packing the residual (from `order` on) smallest. A
        // partition's size for a parameter k is estimated from its sum alone (k + 1 bits a sample and sum >> k for the
        // quotients, a shade under the true count), so each partitioning is weighed without going over the samples
        // again: the sums of the finest partitions, added up for the coarser
        RicePlan PlanRice(const std::vector<int32_t>& res, int n, int order)
        {
            int finest = 0;
            while (finest < 8 && n % (1 << (finest + 1)) == 0 && (n >> (finest + 1)) > order) finest++;
            std::vector<uint64_t> sums(size_t(1) << finest, 0);
            const int finestPart = n >> finest;
            for (int i = order; i < n; i++) sums[size_t(i / finestPart)] += Zigzag(res[size_t(i)]);
            RicePlan best;
            for (int po = finest; po >= 0; po--)
            {
                const int part = n >> po;
                RicePlan plan;
                plan.order = po;
                uint64_t bits = 2 + 4;
                bool wide = false;
                for (int p = 0; p < (1 << po); p++)
                {
                    const uint64_t sum = sums[size_t(p)];
                    const uint64_t count = uint64_t(p == 0 ? part - order : part);
                    int k = 0;
                    while (k < 30 && (count << (k + 1)) <= sum) k++;
                    uint64_t bestBits = std::numeric_limits<uint64_t>::max();
                    int bestK = k;
                    for (int t = std::max(0, k - 1); t <= std::min(30, k + 1); t++)
                    {
                        const uint64_t b = count * uint64_t(t + 1) + (sum >> t);
                        if (b < bestBits) { bestBits = b; bestK = t; }
                    }
                    if (bestK > 14) wide = true;
                    plan.params.push_back(bestK);
                    bits += bestBits;
                }
                bits += uint64_t(1 << po) * (wide ? 5 : 4);
                plan.bits = bits;
                plan.wide = wide;
                if (bits < best.bits) best = plan;
                // the next coarser partitioning's sums: each pair added
                if (po > 0)
                    for (size_t p = 0; p < (size_t(1) << (po - 1)); p++) sums[p] = sums[2 * p] + sums[2 * p + 1];
            }
            return best;
        }

        // one channel's subframe, the smallest of constant (-2), verbatim (-1) and the fixed orders, with its size
        // (the LPC part) the quantised linear predictor of an order: Welch-windowed autocorrelation, Levinson-Durbin,
        // the coefficients rounded to `Precision` bits with the error carried along (as the reference encoder does)
        constexpr int Precision = 14;
        struct Lpc { int order = 0, shift = 0; int32_t coef[32] = {}; };

        bool MakeLpc(const int32_t* x, int n, int order, Lpc& out)
        {
            if (n <= order * 2) return false;
            std::vector<double> w(static_cast<size_t>(n));
            const double half = (n - 1) / 2.0;
            for (int i = 0; i < n; i++) { const double t = (i - half) / half; w[size_t(i)] = double(x[i]) * (1.0 - t * t); }
            double r[33] = {};
            for (int lag = 0; lag <= order; lag++)
            {
                double sum = 0;
                for (int i = lag; i < n; i++) sum += w[size_t(i)] * w[size_t(i - lag)];
                r[lag] = sum;
            }
            if (r[0] <= 0) return false;
            double a[33] = {}, tmp[33];
            double err = r[0];
            for (int i = 1; i <= order; i++)
            {
                double acc = r[i];
                for (int j = 1; j < i; j++) acc -= a[j] * r[i - j];
                const double k = acc / err;
                for (int j = 1; j < i; j++) tmp[j] = a[j] - k * a[i - j];
                for (int j = 1; j < i; j++) a[j] = tmp[j];
                a[i] = k;
                err *= (1.0 - k * k);
                if (err <= 0) return false;
            }
            double cmax = 0;
            for (int j = 1; j <= order; j++) cmax = std::max(cmax, std::abs(a[j]));
            if (cmax <= 0) return false;
            int log2cmax = 0;
            std::frexp(cmax, &log2cmax);
            int shift = Precision - 1 - log2cmax;
            shift = std::clamp(shift, 0, 15);
            const int32_t limit = (1 << (Precision - 1)) - 1;
            double carried = 0;
            for (int j = 0; j < order; j++)
            {
                carried += a[j + 1] * double(1 << shift);
                int32_t q = int32_t(std::lround(carried));
                q = std::clamp(q, -limit - 1, limit);
                carried -= q;
                out.coef[j] = q;
            }
            out.order = order;
            out.shift = shift;
            return true;
        }

        bool LpcResidual(const int32_t* x, int n, const Lpc& lpc, std::vector<int32_t>& out)
        {
            out.assign(size_t(n), 0);
            for (int i = lpc.order; i < n; i++)
            {
                int64_t sum = 0;
                for (int j = 0; j < lpc.order; j++) sum += int64_t(lpc.coef[j]) * x[i - 1 - j];
                const int64_t r = int64_t(x[i]) - (sum >> lpc.shift);
                if (r > INT32_MAX / 2 || r < INT32_MIN / 2) return false;
                out[size_t(i)] = int32_t(r);
            }
            return true;
        }

        // one channel's subframe, the smallest of constant (-2), verbatim (-1), the fixed orders (0-4) and the LPC
        // (100 + its order), with its size
        struct Choice { int kind = -1; RicePlan plan; uint64_t bits = 0; Lpc lpc; };
        Choice Choose(const int32_t* x, int n, int bps)
        {
            Choice c;
            bool constant = true;
            for (int i = 1; i < n && constant; i++) constant = x[i] == x[0];
            if (constant) { c.kind = -2; c.bits = 8 + uint64_t(bps); return c; }
            c.bits = 8 + uint64_t(n) * uint64_t(bps);
            std::vector<int32_t> res;
            for (int order = 0; order <= 4 && order < n; order++)
            {
                Residual(x, n, order, res);
                RicePlan plan = PlanRice(res, n, order);
                if (plan.params.empty()) continue;
                const uint64_t bits = 8 + uint64_t(order) * uint64_t(bps) + plan.bits;
                if (bits < c.bits) { c.bits = bits; c.kind = order; c.plan = std::move(plan); }
            }
            for (int order : { 8, 12 })
            {
                Lpc lpc;
                if (!MakeLpc(x, n, order, lpc) || !LpcResidual(x, n, lpc, res)) continue;
                RicePlan plan = PlanRice(res, n, order);
                if (plan.params.empty()) continue;
                const uint64_t bits = 8 + uint64_t(order) * uint64_t(bps) + 4 + 5 + uint64_t(order) * Precision + plan.bits;
                if (bits < c.bits) { c.bits = bits; c.kind = 100 + order; c.plan = std::move(plan); c.lpc = lpc; }
            }
            return c;
        }

        void Subframe(BitWriter& w, const int32_t* x, int n, int bps, const Choice& c)
        {
            if (c.kind == -2) { w.Put(0, 8); w.PutSigned(x[0], bps); return; }
            if (c.kind == -1)
            {
                w.Put(1 << 1, 8);
                for (int i = 0; i < n; i++) w.PutSigned(x[i], bps);
                return;
            }
            std::vector<int32_t> res;
            int order = c.kind;
            if (c.kind >= 100)
            {
                order = c.lpc.order;
                LpcResidual(x, n, c.lpc, res);
                w.Put(uint64_t(0x20 | (order - 1)) << 1, 8);
                for (int i = 0; i < order; i++) w.PutSigned(x[i], bps);
                w.Put(uint64_t(Precision - 1), 4);
                w.PutSigned(c.lpc.shift, 5);
                for (int j = 0; j < order; j++) w.PutSigned(c.lpc.coef[j], Precision);
            }
            else
            {
                Residual(x, n, order, res);
                w.Put(uint64_t(8 | order) << 1, 8);
                for (int i = 0; i < order; i++) w.PutSigned(x[i], bps);
            }
            w.Put(c.plan.wide ? 1 : 0, 2);
            w.Put(uint64_t(c.plan.order), 4);
            const int part = n >> c.plan.order;
            for (int p = 0; p < (1 << c.plan.order); p++)
            {
                const int k = c.plan.params[size_t(p)];
                w.Put(uint64_t(k), c.plan.wide ? 5 : 4);
                const int from = p == 0 ? order : p * part, to = (p + 1) * part;
                for (int i = from; i < to; i++)
                {
                    const uint32_t u = Zigzag(res[size_t(i)]);
                    w.Unary(u >> k);
                    if (k > 0) w.Put(u & ((1u << k) - 1), k);
                }
            }
        }

        void Utf8Number(std::vector<uint8_t>& out, uint64_t v)
        {
            if (v < 0x80) { out.push_back(uint8_t(v)); return; }
            int extra = v < 0x800 ? 1 : v < 0x10000 ? 2 : v < 0x200000 ? 3 : v < 0x4000000 ? 4 : v < 0x80000000ull ? 5 : 6;
            const uint8_t lead[] = { 0, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC, 0xFE };
            out.push_back(uint8_t(lead[extra] | (v >> (6 * extra))));
            for (int i = extra - 1; i >= 0; i--) out.push_back(uint8_t(0x80 | ((v >> (6 * i)) & 0x3F)));
        }
    }

    std::vector<uint8_t> Encode(std::span<const int16_t> samples, int channels, int rate)
    {
        channels = std::clamp(channels, 1, 2);
        const uint64_t total = samples.size() / size_t(channels);
        std::vector<uint8_t> out = { 'f', 'L', 'a', 'C' };
        {
            BitWriter s;
            s.Put(1, 1); s.Put(0, 7); s.Put(34, 24);                       // the last metadata block, STREAMINFO
            s.Put(BlockSize, 16); s.Put(BlockSize, 16);
            s.Put(0, 24); s.Put(0, 24);                                    // frame sizes not given
            s.Put(uint64_t(rate), 20); s.Put(uint64_t(channels - 1), 3); s.Put(15, 5);
            s.Put(total, 36);
            for (int i = 0; i < 16; i++) s.Put(0, 8);                      // no MD5
            out.insert(out.end(), s.bytes.begin(), s.bytes.end());
        }
        std::vector<int32_t> a(BlockSize), b(BlockSize), mid(BlockSize), side(BlockSize);
        uint64_t frame = 0;
        for (uint64_t start = 0; start < total; start += BlockSize, frame++)
        {
            const int n = int(std::min<uint64_t>(BlockSize, total - start));
            for (int i = 0; i < n; i++)
            {
                a[size_t(i)] = samples[size_t((start + uint64_t(i)) * uint64_t(channels))];
                if (channels == 2) b[size_t(i)] = samples[size_t((start + uint64_t(i)) * 2 + 1)];
            }
            // the stereo form: 0 independent, 8 left/side, 9 right/side, 10 mid/side
            int assignment = channels - 1;
            if (channels == 2)
            {
                for (int i = 0; i < n; i++)
                {
                    side[size_t(i)] = a[size_t(i)] - b[size_t(i)];
                    mid[size_t(i)] = (a[size_t(i)] + b[size_t(i)]) >> 1;
                }
            }
            Choice ca, cb, cs, cm;
            ca = Choose(a.data(), n, 16);
            if (channels == 2)
            {
                cb = Choose(b.data(), n, 16);
                cs = Choose(side.data(), n, 17);
                cm = Choose(mid.data(), n, 16);
                const uint64_t sizes[4] = { ca.bits + cb.bits, ca.bits + cs.bits, cb.bits + cs.bits, cm.bits + cs.bits };
                const int forms[4] = { 1, 8, 9, 10 };
                int best = 0;
                for (int i = 1; i < 4; i++) if (sizes[i] < sizes[best]) best = i;
                assignment = forms[best];
            }
            std::vector<uint8_t> header;
            {
                BitWriter h;
                h.Put(0x3FFE, 14); h.Put(0, 1); h.Put(0, 1);
                h.Put(7, 4);                    // the block size in 16 bits at the end of the header
                h.Put(0, 4);                    // the rate from STREAMINFO
                h.Put(uint64_t(assignment), 4);
                h.Put(4, 3);                    // 16 bits a sample
                h.Put(0, 1);
                header = h.bytes;
            }
            Utf8Number(header, frame);
            header.push_back(uint8_t((n - 1) >> 8));
            header.push_back(uint8_t((n - 1) & 0xFF));
            header.push_back(Crc8(header.data(), header.size()));

            BitWriter body;
            switch (assignment)
            {
            case 0: Subframe(body, a.data(), n, 16, ca); break;
            case 1: Subframe(body, a.data(), n, 16, ca); Subframe(body, b.data(), n, 16, cb); break;
            case 8: Subframe(body, a.data(), n, 16, ca); Subframe(body, side.data(), n, 17, cs); break;
            case 9: Subframe(body, side.data(), n, 17, cs); Subframe(body, b.data(), n, 16, cb); break;
            default: Subframe(body, mid.data(), n, 16, cm); Subframe(body, side.data(), n, 17, cs); break;
            }
            body.Align();
            const size_t at = out.size();
            out.insert(out.end(), header.begin(), header.end());
            out.insert(out.end(), body.bytes.begin(), body.bytes.end());
            const uint16_t crc = Crc16(out.data() + at, out.size() - at);
            out.push_back(uint8_t(crc >> 8));
            out.push_back(uint8_t(crc & 0xFF));
        }
        return out;
    }

    bool Verify(std::span<const uint8_t> flacFile, std::span<const int16_t> samples, int channels, int rate)
    {
        unsigned int ch = 0, sr = 0;
        drflac_uint64 frames = 0;
        drflac_int16* pcm = drflac_open_memory_and_read_pcm_frames_s16(flacFile.data(), flacFile.size(), &ch, &sr, &frames, nullptr);
        if (!pcm) return false;
        const bool same = int(ch) == channels && int(sr) == rate && frames * ch == samples.size() &&
                          std::memcmp(pcm, samples.data(), samples.size() * sizeof(int16_t)) == 0;
        drflac_free(pcm, nullptr);
        return same;
    }

    bool ReadPcmWav(std::span<const uint8_t> wav, std::vector<int16_t>& samples, int& channels, int& rate)
    {
        auto u32 = [&](size_t at) { return uint32_t(wav[at]) | uint32_t(wav[at + 1]) << 8 | uint32_t(wav[at + 2]) << 16 | uint32_t(wav[at + 3]) << 24; };
        auto u16 = [&](size_t at) { return uint16_t(wav[at] | wav[at + 1] << 8); };
        if (wav.size() < 12 || std::memcmp(wav.data(), "RIFF", 4) != 0 || std::memcmp(wav.data() + 8, "WAVE", 4) != 0) return false;
        bool fmt = false;
        for (size_t at = 12; at + 8 <= wav.size();)
        {
            const uint32_t size = u32(at + 4);
            const size_t body = at + 8;
            if (std::memcmp(wav.data() + at, "fmt ", 4) == 0 && size >= 16 && body + 16 <= wav.size())
            {
                if (u16(body) != 1 || u16(body + 14) != 16) return false;
                channels = u16(body + 2);
                rate = int(u32(body + 4));
                if (channels < 1 || channels > 2 || rate <= 0) return false;
                fmt = true;
            }
            else if (std::memcmp(wav.data() + at, "data", 4) == 0 && fmt)
            {
                const size_t bytes = std::min<size_t>(size, wav.size() - body) / size_t(2 * channels) * size_t(2 * channels);
                samples.resize(bytes / 2);
                std::memcpy(samples.data(), wav.data() + body, bytes);
                return true;
            }
            at = body + size + (size & 1);
        }
        return false;
    }
}
