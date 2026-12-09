#include "core/Scenery.h"
#include "core/Bytes.h"

namespace wow
{
    std::vector<SceneryObject> LoadScenery(std::span<const uint8_t> data)
    {
        ByteReader r(data);
        r.U32();
        if (r.U32() != 0x4C4F4D42) throw FormatError("scenery: no BMOL list");
        uint32_t count = r.U32();
        std::vector<SceneryObject> out;
        out.reserve(count);
        for (uint32_t i = 0; i < count; i++)
        {
            SceneryObject o;
            o.type = int32_t(r.U32());
            o.x = int32_t(r.U32());
            o.y = int32_t(r.U32());
            if (o.type >= 0xCF && o.type <= 0xD4) o.extra[0] = int32_t(r.U32());
            else if (o.type >= 445 && o.type <= 447) for (int& e : o.extra) e = int32_t(r.U32());
            else if (o.type == 59) o.extra[0] = int32_t(r.U32());       // (round 606) a station's heading, the engine's own
            out.push_back(o);
        }
        return out;
    }

    std::vector<uint8_t> WriteScenery(const std::vector<SceneryObject>& objects)
    {
        std::vector<uint8_t> out;
        auto put = [&](uint32_t v) { for (int k = 0; k < 4; k++) out.push_back(uint8_t(v >> (8 * k))); };
        put(0);
        put(0x4C4F4D42);
        put(uint32_t(objects.size()));
        for (const SceneryObject& o : objects)
        {
            put(uint32_t(o.type));
            put(uint32_t(o.x));
            put(uint32_t(o.y));
            if (o.type >= 0xCF && o.type <= 0xD4) put(uint32_t(o.extra[0]));
            else if (o.type >= 445 && o.type <= 447) for (int e : o.extra) put(uint32_t(e));
            else if (o.type == 59) put(uint32_t(o.extra[0]));
        }
        return out;
    }
}
