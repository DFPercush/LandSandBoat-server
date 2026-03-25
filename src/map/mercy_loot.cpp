
// TODO: This way of caching values only works on uni-servers that only have a single process
// running all zones. For larger distributed systems, we need to go back to using database queries.

//#include <map.h>
#include "mercy_loot.h"
#include "entities/charentity.h"
#include <type_traits>
#include <utils/itemutils.h>
#include <utils/itemutils.h>
#include <concepts>
#include "common/cbasetypes.h"
#include "common/database.h"
#include "common/xirand.h"
#include "utils/zoneutils.h"

#include "map/trade_container.h"

#include "enums/chat_message_type.h"
#include "packets/s2c/0x017_chat_std.h"

#include <unordered_map>
#include <cstddef>
#include <chrono>
using time_point = std::chrono::system_clock::time_point;

namespace mercy
{
    uint64 hash64(uint64 h) noexcept;
}

namespace std
{
    template <> struct hash<DropItem_t> { size_t operator () (const DropItem_t& d) const noexcept
    {
        uint64 h = ((uint64_t)d.hasFixedRate << 40) | ((uint64_t)d.DropType << 32) | (d.DropRate << 16) | d.ItemID;
        h = mercy::hash64(h);
        return h;
    }};
    template <> struct hash<DropGroup_t> { size_t operator () (const DropGroup_t& g) const noexcept
    {
        uint64 h = g.GroupRate ^ (uint64_t)g.hasFixedRate << 16;
        for (const DropItem_t& item : g.Items)
        {
            h ^= hash<DropItem_t>()(item);
        }
        return h;
    }};
}


namespace mercy
{


void messagePlayer(CCharEntity* PChar, const std::string& message)
{
    auto messageType = MESSAGE_SYSTEM_1;
    auto name = "";

    PChar->pushPacket<GP_SERV_COMMAND_CHAT_STD>(PChar, messageType, message, name);
}
void messagePlayer(uint32 charid, const std::string& message)
{
    auto base = zoneutils::GetChar(charid);
    if (base->objtype == TYPE_PC)
    {
        messagePlayer(dynamic_cast<CCharEntity*>(base), message);
    }
}

static_assert(sizeof(time_t) == sizeof(uint64), "time_t must be 64 bits.");
inline uint64 time64() { return static_cast<uint64>(time(nullptr)); }

struct SynthKey
{
    uint32 charid;
    uint16 itemid;
    uint8 qty;
    bool operator == (const SynthKey& other) const
    {
        uint64 me = ((uint64)charid) | ((uint64)itemid << 32) | ((uint64)qty << 48);
        uint64 them = ((uint64)other.charid) | ((uint64)other.itemid << 32) | ((uint64)other.qty << 48);
        return (me == them);
        //return charid == other.charid && itemid == other.itemid && qty == other.qty;
    }
};

struct ProgressCacheValue
{
    time_t lastUpdate;
    uint16 progress;
    bool dirty;
};

struct DropGroupKey
{
    uint32 charid;
    uint16 dropid;
    uint16 iGroup;
    bool operator == (const DropGroupKey& other) const
    {
        uint64 me = ((uint64)charid) | ((uint64)dropid << 32) | ((uint64)iGroup << 48);
        uint64 them = ((uint64)other.charid) | ((uint64)other.dropid << 32) | ((uint64)other.iGroup << 48);
        return (me == them);
        //return charid == other.charid && dropid == other.dropid && iGroup == other.iGroup;
    }
};

//struct GroupItemKey
//{
//    uint16 charid;
//    uint16 dropid;
//    uint16 igroup;
//    bool operator == (const GroupItemKey& other) const
//    {
//        return charid == other.charid && dropid == other.dropid && igroup == other.igroup;
//    }
//};


struct DedupKey
{
    uint32 charid;
    uint32 dropid;
    uint16 itemid;
    uint8 type;
    uint8 igroup;
    bool operator == (const DedupKey& other) const
    {
        //return type == other.type && charid == other.charid && dropid == other.dropid && igroup == other.igroup;
        return (memcmp(this, &other, sizeof(DedupKey)) == 0);
    }
};

struct DedupValue
{
    time_t lastUpdate;
    uint32 obtained;
    bool dirty;
};

struct ItemKey
{
    uint32 charid;
    uint16 itemid;
    bool operator == (const ItemKey& other) const
    {
        uint64 me = ((uint64)charid) | ((uint64)itemid << 32);
        uint64 them = ((uint64)other.charid) | ((uint64)other.itemid << 32);
        return (me == them);
    }
};

struct ItemValue
{
    time_t lastUpdate;
    uint16 progress;
    bool dirty;
};



/*
template <typename T>
size_t hash(const T& t)
//    requires std::is_trivially_copyable_v<T>
{
    uint64 h = *(uint64*)this;
}
*/



uint64 hash64(uint64 h) noexcept
{
    //uint64 h = ((uint64)key.charid) | ((uint64)key.itemid << 32) | ((uint64)key.qty << 48);
    h ^= h >> 33;
    h *= 0xff51afd7ed558ccdL;
    h ^= h >> 33;
    h *= 0xc4ceb9fe1a85ec53L;
    h ^= h >> 33;
    return h;
}


template <typename T> struct hash { size_t operator () (const T& key) const noexcept { return 0; }};

template <> struct hash<SynthKey> { size_t operator () (const SynthKey& key) const noexcept
{
    return hash64(((uint64)key.charid) | ((uint64)key.itemid << 32) | ((uint64)key.qty << 48));
}};

template <> struct hash<DropGroupKey> { size_t operator () (const DropGroupKey& key) const noexcept
{
    return hash64(((uint64)key.charid) | ((uint64)key.dropid << 32) | ((uint64)key.iGroup << 48));
}};

template <> struct hash<DedupKey> { size_t operator () (const DedupKey& key) const noexcept
{
    uint64 a = hash64(((uint64)key.charid) | ((uint64)key.dropid << 32));
    uint64 b = hash64((uint64)key.itemid | ((uint64)key.type << 16) | ((uint64)key.igroup << 24));
    return a ^ b;
}};

template <> struct hash<ItemKey> { size_t operator () (const ItemKey& key) const noexcept
{
    return ((uint64)key.charid) | ((uint64)key.itemid << 32);
}};

//} // namespace mercy
//namespace std {
//    template <> struct hash<mercy::SynthKey>
//    {
//        size_t operator () (const mercy::SynthKey& key) const
//        {
//            uint64 h = ((uint64)key.charid) | ((uint64)key.itemid << 32) | ((uint64)key.qty << 48);
//            h ^= h >> 33;
//            h *= 0xff51afd7ed558ccdL;
//            h ^= h >> 33;
//            h *= 0xc4ceb9fe1a85ec53L;
//            h ^= h >> 33;
//            return h;
//        }
//    };
//} // namespace std
//
//namespace mercy
//{

std::unordered_map<SynthKey, ProgressCacheValue, hash<SynthKey>> synthCache;
std::unordered_map<DropGroupKey, ProgressCacheValue, hash<DropGroupKey>> groupCache;
std::unordered_map<DedupKey, DedupValue, hash<DedupKey>> dedupCache;
std::unordered_map<ItemKey, ItemValue, hash<ItemKey>> itemCache;

//template <typename K, typename V> const V& getOrDefault(std::unordered_map<K, V> m, const K& key, const V& def)
//{
//    auto it = m.find(key);
//    if (it != m.end())
//    {
//        return it->second;
//    }
//    return def;
//}


const CCharEntity* getMercyPlayer(const CCharEntity* player)
{
    TracyZoneScoped;
    auto ret = player;
    if (player->PParty != nullptr)
    {
        bool mercyUseQM = settings::get<bool>("map.MERCY_USE_QUARTERMASTER");
        bool mercyUseLeader = settings::get<bool>("map.MERCY_USE_LEADER");
        if (mercyUseQM && player->PParty->GetQuarterMaster() != nullptr)
        {
            ret = dynamic_cast<const CCharEntity*>(player->PParty->GetQuarterMaster());
        }
        else if (mercyUseLeader && player->PParty->m_PAlliance != nullptr)
        {
            ret = dynamic_cast<const CCharEntity*>(player->PParty->m_PAlliance->getMainParty()->GetLeader());
        }
        else if (mercyUseLeader)
        {
            ret = dynamic_cast<const CCharEntity*>(player->PParty->GetLeader());
        }
    }
    return ret;
}


uint16 getItemProgress(uint32 charid, uint16 itemid) noexcept
{
    TracyZoneScoped;
    ItemKey k {charid, itemid};
    auto it = itemCache.find(k);
    if (it != itemCache.end())
    {
        return it->second.progress;
    }
    return 0;
}

uint16 getSynthProgress(uint32 charid, uint16 itemid, uint8 qty) noexcept
{
    TracyZoneScoped;
    uint16 ret = 0;
    SynthKey key = {charid, itemid, qty};
    auto it = synthCache.find(key);
    if (it != synthCache.end())
    {
        ret = it->second.progress;
    }

    std::string itemName;
    auto item = itemutils::GetItem(itemid);
    if (item != nullptr)
    {
        itemName = item->getName();
    }

    std::string msg = std::format("getSynthProgress({}): {:.1f}%", itemName, ret / 10.f);
    messagePlayer(charid, msg);

    return ret;

	//static constexpr char readQuery[] = "SELECT progress FROM mercy_synth WHERE charid=%d AND itemid=%d AND qty=%d";
    //if (sql->Query(readQuery, charid, itemid, qty) != SQL_SUCCESS)
    //{
    //    ShowError("TryMercyLoot / getItemProgress failed.");
    //    return 0;
    //}
    //if (sql->NumRows() == 0) { return 0; }
    //if (sql->NumRows() > 1) { ShowError("Unique constraint failure"); }

    //if (sql->NextRow() != SQL_SUCCESS)
    //{
    //   ShowError("NextRow failed.");
    //   return 0;
    //}
    //uint16 progress = (uint16)sql->GetUIntData(0);

    //synthCache[key] = ProgressCacheValue {time(nullptr), progress, false};

    //return progress;

}

uint16 getSynthProgress(const CCharEntity* player, uint16 itemid, uint8 qty)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    return getSynthProgress(charid, itemid, qty);
}

uint16 getItemProgress(const CCharEntity* player, uint16 itemid)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    return getItemProgress(charid, itemid);
}

void setItemProgress(uint32 charid, uint16 itemid, uint16 progress)
{
    TracyZoneScoped;
    ItemKey key = {charid, itemid};
    itemCache[key] = ItemValue {time(nullptr), progress, true};
}

void setItemProgress(const CCharEntity* player, uint16 itemid, uint16 progress)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    setItemProgress(charid, itemid, progress);
}

void setSynthProgress(uint32 charid, uint16 itemid, uint8 qty, uint16 progress)
{
    TracyZoneScoped;
    SynthKey key = {charid, itemid, qty};
    synthCache[key] = ProgressCacheValue {time(nullptr), progress, true};
    auto item = itemutils::GetItem(itemid);
    std::string itemName;
    if (item != nullptr)
    {
        itemName = item->getName();
    }
    auto msg = std::format("setSynthProgress({}): {:.1f}%", itemName, progress / 10.f);
    messagePlayer(charid, msg);
}

void setSynthProgress(const CCharEntity* player, uint16 itemid, uint8 qty, uint16 progress)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    setSynthProgress(charid, itemid, qty, progress);
}



void ClearItem(uint32 charid, uint16 itemid)
{
    TracyZoneScoped;
    setItemProgress(charid, itemid, 0);
    //ItemKey k{charid, itemid};
    //auto it = itemCache.find(k);
    //if (it != itemCache.end()) { itemCache.erase(it); }
}
void ClearSynth(uint32 charid, uint16 itemid, uint8 qty)
{
    TracyZoneScoped;
    setSynthProgress(charid, itemid, qty, 0);
    //SynthKey key = {charid, itemid, qty};
    //auto it = synthCache.find(key);
    //if (it != synthCache.end()) { synthCache.erase(it); }
}
void ClearItem(const CCharEntity* player, uint16 itemid, uint8 qty)
{
    TracyZoneScoped;
    auto charid = getMercyPlayer(player);
    setItemProgress(charid, itemid, 0);
    //player = getMercyPlayer(player);
    //auto charid = player->id;
    //ClearItem(charid, itemid);
}

//std::optional<std::pair<uint16_t, uint8_t>>
SynthHQResult
SynthHQ(uint32_t charid, uint16 chance1)
//	uint16_t itemid1, uint8_t qty1, uint16_t chance1,
//	uint16_t itemid2, uint8_t qty2, uint16_t chance2,
//	uint16_t itemid3, uint8_t qty3, uint16_t chance3)
{
    TracyZoneScoped;

    // get player object from id
    CCharEntity* player = dynamic_cast<CCharEntity*>(zoneutils::GetChar(charid));
    auto cc = player->CraftContainer;

    //uint16 nqid  = cc->getItemID(11);
    uint16 itemid1 = cc->getItemID(12);
    uint16 itemid2 = cc->getItemID(13);
    uint16 itemid3 = cc->getItemID(14);

    //uint8 nqqty  = cc->getInvSlotID(11);
    uint8 qty1 = cc->getInvSlotID(12);
    uint8 qty2 = cc->getInvSlotID(13);
    uint8 qty3 = cc->getInvSlotID(14);

    uint16 chance2 = chance1 >> 2;
    uint16 chance3 = chance1 >> 4;


	//if (qty3 != 0 && itemid3 != itemid2 && qty3 != qty2)
    //if (hq3qty != 0 && hq3id != hq2id && hq3qty != hq2qty)
	{
		uint16 progress3 = getSynthProgress(charid, itemid3, qty3);
        //if (sql->Query(readQuery, charid, itemid3, qty3) != SQL_SUCCESS)
        //{
        //    ShowError("readQuery failed.");
        //    return {};
        //}
        //if (sql->NumRows() == 0) { return {}; }
        //if (sql->NumRows() > 1) { ShowError("Unique constraint failure"); }
        //if (sql->NextRow() != SQL_SUCCESS)
        //{
        //   ShowError("NextRow failed.");
        //}
        //progress3 = (uint16)sql->GetUIntData(0);

		progress3 += chance3;
		if (progress3 >= 1000)
		{
			//if (sql->Query(deleteQuery, charid, itemid3, qty3) != SQL_SUCCESS) { ShowError("deleteQuery failed."); }
			//if (sql->Query(deleteQuery, charid, itemid2, qty2) != SQL_SUCCESS) { ShowError("deleteQuery failed."); }
			//if (sql->Query(deleteQuery, charid, itemid1, qty1) != SQL_SUCCESS) { ShowError("deleteQuery failed."); }
            ClearSynth(charid, itemid3, qty3);
            ClearSynth(charid, itemid2, qty2);
            ClearSynth(charid, itemid1, qty1);
            //ShowDebug("TryMercyLoot() returning hq3");
			//return std::pair{itemid3, qty3};
            return SynthHQResultContents{itemid3, qty3, synthutils::SYNTHESIS_HQ3};
		}
		else
		{
            //ShowDebug("Updating hq3 progress");
			//if (sql->Query(writeQuery, charid, itemid3, qty3, progress3, progress3) != SQL_SUCCESS) { ShowError("writeQuery failed"); }
            setSynthProgress(charid, itemid3, qty3, progress3);
		}
	}
	if (qty2 != 0 && itemid2 != itemid1 && qty2 != qty1)
	{
		uint16 progress2 = getSynthProgress(charid, itemid2, qty2);  // sql->Query(readQuery, charid, itemid2, qty2);
		progress2 += chance2;
		if (progress2 >= 1000)
		{
			//sql->Query(deleteQuery, charid, itemid2, qty2);
			//sql->Query(deleteQuery, charid, itemid1, qty1);
            ClearSynth(charid, itemid2, qty2);
            ClearSynth(charid, itemid1, qty1);
            //ShowDebug("TryMercyLoot() returning hq2");
			//return std::pair{itemid2, qty2};
            return SynthHQResultContents { itemid2, qty2, synthutils::SYNTHESIS_HQ2 };
		}
		else
		{
            //ShowDebug("Updating hq2 progress");
			//sql->Query(writeQuery, charid, itemid2, qty2, progress2, progress2);
            setSynthProgress(charid, itemid2, qty2, progress2);
		}
	}
	if (qty1 != 0)
	{
		uint16 progress1 = getSynthProgress(charid, itemid1, qty1); //sql->Query(readQuery, charid, itemid1, qty1);
		progress1 += chance1;
		if (progress1 >= 1000)
		{
			//sql->Query(deleteQuery, charid, itemid1, qty1);
            ClearSynth(charid, itemid1, qty1);
            //ShowDebug("TryMercyLoot() returning hq1");
            //return std::pair{itemid1, qty1};
            return SynthHQResultContents { itemid1, qty1, synthutils::SYNTHESIS_HQ };
		}
		else
		{
            //ShowDebug("Updating hq1 progress");
			//sql->Query(writeQuery, charid, itemid1, qty1, progress1, progress1);
            setSynthProgress(charid, itemid1, qty1, progress1);
		}
	}
    return {};
}

//std::optional<std::pair<uint16_t, uint8_t>>
SynthHQResult
SynthHQ(const CCharEntity* player, uint16 chance1)
//	uint16_t itemid1, uint8_t qty1, uint16_t chance1,
//	uint16_t itemid2, uint8_t qty2, uint16_t chance2,
//	uint16_t itemid3, uint8_t qty3, uint16_t chance3)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    //return SynthHQ(charid, itemid1, qty1, chance1, itemid2, qty2, chance2, itemid3, qty3, chance3);
    return SynthHQ(charid, chance1);
}

int32 save()
{
    TracyZoneScoped;

    int32 ret = 0;
    //ShowDebug("mercy::save()");

	//static constexpr char writeQuery[] = "INSERT INTO mercy_item VALUES (%d, %d, %d, %d) ON DUPLICATE KEY UPDATE progress=%d;";
	//static constexpr char synthWriteQuery[] = "INSERT INTO mercy_synth VALUES (?, ?, ?, ?) ON DUPLICATE KEY UPDATE progress=?";
    auto now = time64();
    auto it = synthCache.begin();
    while (it != synthCache.end())
    {
        if (it->second.dirty && it->second.progress == 0)
        {
            //ShowDebug(fmt::format("Clearing sql item progress for charid={}, itemid={}, qty={}", it->first.charid, it->first.itemid, it->first.qty));

            //if (sql->Query("DELETE FROM mercy_item WHERE charid=%d AND itemid=%d AND qty=%d;", it->first.charid, it->first.itemid, it->first.qty) != SQL_SUCCESS)
            auto rdel = db::preparedStmt("DELETE FROM mercy_synth WHERE charid=? AND itemid=? AND qty=?", it->first.charid, it->first.itemid, it->first.qty);
            if (rdel->rowsAffected() == -1)
            {
                ret++;
                ShowError("mercy::save(): SQL error attempting to delete from mercy_synth");
            }
            else { it->second.dirty = false; }
        }
        else if (it->second.dirty)
        {
            //if (sql->Query(writeQuery, it->first.charid, it->first.itemid, it->first.qty, it->second.progress, it->second.progress) != SQL_SUCCESS)
            auto rins = db::preparedStmt(
                "INSERT INTO mercy_synth (charid, itemid, qty, progress, last_update) VALUES (?, ?, ?, ?, ?) ON DUPLICATE KEY UPDATE progress=?, last_update=?",
                it->first.charid, it->first.itemid, it->first.qty, it->second.progress, now, it->second.progress, now);
            if (rins->rowsAffected() == -1)
            {
                ret++;
                ShowError("PersistProgressCache failed.");
            }
            else { it->second.dirty = false; }
        }
        auto itcp = it;
        it++;
        //if (now - itcp->second.lastUpdate > 3600)
        if (itcp->second.progress == 0 && !itcp->second.dirty)
        {
            synthCache.erase(itcp);
        }
    }

    auto itGroup = groupCache.begin();
    //char dropDeleteQuery[] = "DELETE FROM mercy_group WHERE charid=%d AND dropid=%d AND igroup=%d;";
    //char dropWriteQuery [] = "INSERT INTO mercy_group VALUES (%d, %d, %d, %d) ON DUPLICATE KEY UPDATE progress=%d;";
    //char groupDeleteQuery[] = "DELETE FROM mercy_group WHERE charid=? AND dropid=? AND igroup=?";
    //char groupWriteQuery [] = "INSERT INTO mercy_group () VALUES (?, ?, ?, ?) ON DUPLICATE KEY UPDATE progress=?";
    while (itGroup != groupCache.end())
    {
        if (itGroup->second.dirty && itGroup->second.progress == 0)
        {
            //ShowDebug(fmt::format("Clearing sql group progress for charid={}, dropid={}, igroup={}",
            //            itGroup->first.charid, itGroup->first.dropid, itGroup->first.iGroup));
            //clear(itGroup->first.charid, itGroup->first.dropid, itGroup->first.iGroup);
            //if (sql->Query(groupDeleteQuery, itGroup->first.charid, itGroup->first.dropid, itGroup->first.iGroup) != SQL_SUCCESS)
            auto rdrop = db::preparedStmt("DELETE FROM mercy_group WHERE charid=? AND dropid=? AND igroup=?", itGroup->first.charid, itGroup->first.dropid, itGroup->first.iGroup);
            if (rdrop->rowsAffected() == -1)
            {
                ret++;
                ShowError("mercy::save(): SQL error attempting to delete from mercy_group");
            }
            else { itGroup->second.dirty = false; }
        }
        else if (itGroup->second.dirty)
        {
            //if (sql->Query(groupWriteQuery, itGroup->first.charid, itGroup->first.dropid, itGroup->first.iGroup, itGroup->second.progress, itGroup->second.progress) != SQL_SUCCESS)
            auto rdw = db::preparedStmt(
                "INSERT INTO mercy_group (charid, dropid, igroup, progress, last_update) ON DUPLICATE KEY UPDATE progress=?, last_update=?",
                itGroup->first.charid, itGroup->first.dropid, itGroup->first.iGroup, itGroup->second.progress, now, itGroup->second.progress, now);
            if (rdw->rowsAffected() == -1)
            {
                ret++;
                ShowError("mercy::save(): SQL error attempting to write mercy_group");
            }
            else { itGroup->second.dirty = false; }
        }
        auto itcp = itGroup;
        itGroup++;
        //if (now - itcp->second.lastUpdate > 3600)
        if (itcp->second.progress == 0 && !itcp->second.dirty)
        {
            groupCache.erase(itcp);
        }
    }

    auto itDedup = dedupCache.begin();
    while (itDedup != dedupCache.end())
    {
        if (itDedup->second.dirty && itDedup->second.obtained == 0)
        {
            ShowDebug(fmt::format("Clearing sql dedup progress for charid={}, dropid={}, itemid={}, droptype={}, igroup={}", itDedup->first.charid, itDedup->first.dropid, itDedup->first.itemid, itDedup->first.type, itDedup->first.igroup));
            //if (sql->Query("DELETE FROM mercy_dedup WHERE charid=%d AND dropid=%d AND itemid=%d AND droptype=%d AND igroup=%d;", itDedup->first.charid, itDedup->first.dropid, itDedup->first.itemid, itDedup->first.type, itDedup->first.igroup) != SQL_SUCCESS)
            auto r = db::preparedStmt("DELETE FROM mercy_dedup WHERE charid=? AND dropid=? AND itemid=? AND droptype=? AND igroup=?", itDedup->first.charid, itDedup->first.dropid, itDedup->first.itemid, itDedup->first.type, itDedup->first.igroup);
            if (r->rowsAffected() == -1)
            {
                ret++;
                ShowError("mercy::save(): SQL error attempting to delete from mercy_dedup.");
            }
            else { itDedup->second.dirty = false; }
        }
        else if (itDedup->second.dirty)
        {
            //if (sql->Query("INSERT INTO mercy_dedup (charid, dropid, itemid, droptype, igroup, obtained) VALUES (%d, %d, %d, %d, %d, %d) ON DUPLICATE KEY UPDATE obtained=%d;",
            //    itDedup->first.charid, itDedup->first.dropid, itDedup->first.itemid, itDedup->first.type, itDedup->first.igroup, itDedup->second.obtained, itDedup->second.obtained)
            //    != SQL_SUCCESS)
            auto r = db::preparedStmt(
                "INSERT INTO mercy_dedup (charid, dropid, itemid, droptype, igroup, obtained, last_update) VALUES (?, ?, ?, ?, ?, ?) ON DUPLICATE KEY UPDATE obtained=?, last_update=?",
                itDedup->first.charid, itDedup->first.dropid, itDedup->first.itemid, itDedup->first.type, itDedup->first.igroup, itDedup->second.obtained, now, itDedup->second.obtained, now);
            if (r->rowsAffected() == -1)
            {
                ret++;
                ShowError("mercy::save(): SQL error attempting to write mercy_dedup.");
            }
            else { itDedup->second.dirty = false; }
        }
        auto itcp = itDedup;
        itDedup++;
        //if (itcp->second.lastUpdate - now > 3600)
        if (itcp->second.obtained == 0 && !itcp->second.dirty)
        {
            dedupCache.erase(itcp);
        }
    }

    auto itItem = itemCache.begin();
    while (itItem != itemCache.end())
    {
        if (itItem->second.dirty && itItem->second.progress == 0)
        {
            auto rDelItem = db::preparedStmt("DELETE FROM mercy_item WHERE charid=? AND itemid=?", itItem->first.charid, itItem->first.itemid);
            if (rDelItem->rowsAffected() == -1)
            {
                ret++;
                ShowError("mercy::save(): SQL error attempting to delete from mercy_item.");
            }
            else
            {
                itItem->second.dirty = false;
            }
        }
        else if (itItem->second.dirty)
        {
            auto r = db::preparedStmt(
                "INSERT INTO mercy_item (charid, itemid, progress, last_update) VALUES (?, ?, ?, ?) ON DUPLICATE KEY UPDATE progress=?, last_update=?",
                itItem->first.charid, itItem->first.itemid, itItem->second.progress, now, itItem->second.progress, now);
            if (r->rowsAffected() == -1)
            {
                ret++;
                ShowError("mercy::save(): SQL error attempting to write mercy_item.");
            }
            else
            {
                itItem->second.dirty = false;
            }
        }
        auto itcp = itItem;
        itItem++;
        if (itcp->second.progress == 0 && !itcp->second.dirty)
        {
            itemCache.erase(itcp);
        }
    }
    return 0;
}

bool load()
{
    TracyZoneScoped;
    static_assert(sizeof(time_t) == sizeof(uint64), "time_t must be 64 bits");

    decltype(dedupCache) dedupLoad;
    decltype(synthCache) synthLoad;
    decltype(groupCache) groupLoad;


    try
    {
        auto dedup = db::preparedStmt("SELECT charid, dropid, igroup, droptype, itemid, obtained_count, last_update FROM mercy_dedup");
        while (dedup->next())
        {
            uint32 charid = dedup->get<uint32>("charid");
            uint32 dropid = dedup->get<uint32>("dropid");
            uint8 igroup = dedup->get<uint8>("igroup");
            uint8 type = dedup->get<uint8>("droptype");
            uint16 itemid = dedup->get<uint16>("itemid");
            uint32 obtained = dedup->get<uint32>("obtained");
            uint64 lastUpdateInt = dedup->get<uint64>("last_update");
            static_assert(sizeof(time_t) == sizeof(uint64), "time_t must be 64 bits");
            time_t lastUpdate = (time_t)lastUpdateInt;
            DedupKey key {charid, dropid, itemid, type, igroup};
            dedupLoad[key] = DedupValue {lastUpdate, obtained, false};
        }

        auto group = db::preparedStmt("SELECT charid, dropid, igroup, progress, last_update FROM mercy_group");
        while (group->next())
        {
            uint32 charid = group->get<uint32>("charid");
            uint16 dropid = group->get<uint16>("dropid");
            uint16 igroup = group->get<uint16>("igroup");
            uint16 progress = group->get<uint16>("progress");
            uint64 lastUpdateInt = group->get<uint64>("last_update");
            time_t lastUpdate = (time_t)lastUpdateInt;
            DropGroupKey key {charid, dropid, igroup};
            groupLoad[key] = ProgressCacheValue {lastUpdate, progress, false};
        }

        auto synth = db::preparedStmt("SELECT charid, itemid, qty, progress, last_update FROM mercy_synth");
        while (synth->next())
        {
            uint32 charid = synth->get<uint32>("charid");
            uint16 itemid = synth->get<uint16>("itemid");
            uint8 qty = synth->get<uint8>("qty");
            uint16 progress = synth->get<uint16>("progress");
            uint64 lastUpdateInt = synth->get<uint64>("last_update");
            time_t lastUpdate = (time_t)lastUpdateInt;
            SynthKey key {charid, itemid, qty};
            synthLoad[key] = ProgressCacheValue {lastUpdate, progress, false};
        }

        auto items = db::preparedStmt("SELECT charid, itemid, progress, last_update FROM mercy_item");
        while (items->next())
        {
            uint32 charid = items->get<uint32>("charid");
            uint16 itemid = items->get<uint16>("itemid");
            uint16 progress = items->get<uint16>("progress");
            uint64 lastUpdateInt = items->get<uint64>("last_update");
            time_t lastUpdate = (time_t)lastUpdateInt;
            ItemKey key {charid, itemid};
            itemCache[key] = ItemValue {lastUpdate, progress, false};
        }
    }
    catch (const std::exception& e)
    {
        ShowErrorFmt("mercy::load() threw exception: {}", e.what());
        return false;
    }
    dedupCache = std::move(dedupLoad);
    groupCache = std::move(groupLoad);
    synthCache = std::move(synthLoad);
    return true;
}

int32 PersistProgressCache(timer::time_point tick, CTaskManager::CTask* PTask)
{
    TracyZoneScoped;

    (void)PTask;
    (void)tick;
    save();
    return 0;
}


void setGroupProgress(uint32 charid, uint16 dropid, uint16 iGroup, uint16 progress)
{
    TracyZoneScoped;
    //ShowDebug(fmt::format("mercy::setGroupProgress({}, {}, {}, {})", charid, dropid, iGroup, progress));
    DropGroupKey key = {charid, dropid, iGroup};
    groupCache[key] = ProgressCacheValue {time(nullptr), progress, true};
}
void setGroupProgress(const CCharEntity* player, uint16 dropid, uint16 iGroup, uint16 progress)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    setGroupProgress(charid, dropid, iGroup, progress);
}

uint16 getGroupProgress(uint32 charid, uint16 dropid, uint16 iGroup)
{
    TracyZoneScoped;
    //ShowDebug(fmt::format("mercy::getGroupProgress({}, {}, {}, {})", charid, dropid, iGroup));
    DropGroupKey key = {charid, dropid, iGroup};
    auto it = groupCache.find(key);
    if (it != groupCache.end())
    {
        return it->second.progress;
    }
    return 0;

    //static constexpr char readQuery[] = "SELECT progress FROM mercy_group WHERE charid=%d AND dropid=%d AND igroup=%d";
    //if (sql->Query(readQuery, charid, dropid, iGroup) != SQL_SUCCESS)
    //{
    //    ShowError("readQuery failed.");
    //    return 0;
    //}
    //if (sql->NumRows() > 1) { ShowError("Unique constraint failure"); }
    //if (sql->NumRows() == 0)
    //{
    //    setGroupProgress(charid, dropid, iGroup, 0);
    //    //ShowDebug("return 0;");
    //    return 0;
    //}
    //if (sql->NextRow() != SQL_SUCCESS)
    //{
    //   ShowError("NextRow failed.");
    //}
    //uint16 progress = (uint16)sql->GetUIntData(0);
    //groupCache[key] = ProgressCacheValue {time(nullptr), progress, false};
    ////ShowDebug(fmt::format("return {};", progress));
    //return progress;
}
uint16 getGroupProgress(const CCharEntity* player, uint16 dropid, uint16 iGroup)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    return getGroupProgress(charid, dropid, iGroup);
}

bool DropGroup(uint32 charid, uint16 dropid, uint16 iGroup, uint16 chance)
{
    TracyZoneScoped;

    //ShowDebug(fmt::format("mercy::DropGroup({}, {}, {}, {})", charid, dropid, iGroup, chance));

    uint16 progress = getGroupProgress(charid, dropid, iGroup);
    progress += chance;
    //ShowDebug(fmt::format("progress == {}", progress));
    if (progress >= 1000)
    {
        setGroupProgress(charid, dropid, iGroup, 0);
        return true;
    }
    else
    {
        setGroupProgress(charid, dropid, iGroup, progress);
        return false;
    }
}
bool DropGroup(const CCharEntity* player, uint16 dropid, uint16 iGroup, uint16 chance)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    return DropGroup(charid, dropid, iGroup, chance);
}

void ClearGroup(uint32 charid, uint16 dropid, uint16 iGroup)
{
    TracyZoneScoped;

    //ShowDebug(fmt::format("mercy::ClearGroup({}, {}, {})", charid, dropid, iGroup));

    setGroupProgress(charid, dropid, iGroup, 0);
}
void ClearGroup(const CCharEntity* player, uint16 dropid, uint16 iGroup)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    ClearGroup(charid, dropid, iGroup);
}


bool DropItem(uint32 charid, uint16 itemid, uint16 chance)
{
    TracyZoneScoped;

    //ShowDebug(fmt::format("mercy::DropItem({}, {}, {})", charid, itemid, chance));

    //static constexpr char readQuery[] = "SELECT progress FROM mercy_drop_item WHERE charid=%d AND itemid=%d";
    //static constexpr char writeQuery[] = "INSERT INTO mercy_drop_item VALUES (%d, %d, %d) ON DUPLICATE KEY UPDATE progress=%d";
    uint16 progress = getItemProgress(charid, itemid);
    progress += chance;
    //ShowDebug(fmt::format("progress == {}", progress));
    if (progress >= 1000)
    {
        //setItemProgress(charid, itemid, 0);
        ClearItem(charid, itemid);
        return true;
    }
    else
    {
        setItemProgress(charid, itemid, progress);
        return false;
    }
}

bool DropItem(const CCharEntity* player, uint16 itemid, uint16 chance)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    return DropItem(charid, itemid, chance);
}


uint32 getNumObtainedFromGroup(uint8 type, uint32 charid, uint16 dropid, uint8 igroup, uint16 itemid)
{
    TracyZoneScoped;
    DedupKey key = {charid, dropid, itemid, type, igroup};
    auto it = dedupCache.find(key);
    if (it != dedupCache.end())
    {
        return it->second.obtained;
    }
    return 0;

    //static constexpr char readQuery[] = "SELECT obtained FROM mercy_dedup WHERE charid=%d AND dropid=%d AND itemid=%d AND droptype=%d AND igroup=%d";
    //if (sql->Query(readQuery, charid, dropid, itemid, type, igroup) != SQL_SUCCESS)
    //{
    //    ShowError("readQuery failed.");
    //    return 0;
    //}
    //if (sql->NumRows() > 1) { ShowError("Unique constraint failure"); }
    //if (sql->NumRows() == 0)
    //{
    //    dedupCache[key] = DedupValue {time(nullptr), 0, false};
    //    return 0;
    //}
    //if (sql->NextRow() != SQL_SUCCESS)
    //{
    //   ShowError("NextRow failed.");
    //}
    //uint32 obtained = (uint32)sql->GetUIntData(0);
    //dedupCache[key] = DedupValue {time(nullptr), obtained, false};
    //return obtained;
}
uint32 getNumObtainedFromGroup(uint8 type, const CCharEntity* player, uint16 dropid, uint8 igroup, uint16 itemid)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    return getNumObtainedFromGroup(type, charid, dropid, igroup, itemid);
}

void setNumObtainedFromGroup(uint8 type, uint32 charid, uint16 dropid, uint8 igroup, uint16 itemid, uint32 obtained)
{
    TracyZoneScoped;
    DedupKey key = {charid, dropid, itemid, type, igroup};
    dedupCache[key] = DedupValue {time(nullptr), obtained, true};
}

void setNumObtainedFromGroup(uint8 type, const CCharEntity* player, uint16 dropid, uint8 igroup, uint16 itemid, uint32 obtained)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    setNumObtainedFromGroup(type, charid, dropid, igroup, itemid, obtained);
}


inline bool feq(double a, double b, double threshold = 1e-4)
{
    return fabs(a - b) < threshold * std::min(fabs(a), fabs(b));
}

uint32 Deduplicate(uint8 type, uint32 charid, uint32 dropid, uint8 igroup, const std::vector<std::pair<uint16, uint16>>& rates)
//uint32 Deduplicate(uint8 type, uint32 charid, uint32 dropid, uint8 igroup, std::span<const DropItem_t> rates)
//uint32 Deduplicate(uint8 dup_type, CCharEntity* player, DropGroup_t* dgroup)
{
    TracyZoneScoped;
    double vmin = 1e20;
    //uint32 imin;
    double totalObtained = 0;
    static thread_local std::vector<uint32> ieq;
    //uint32 charid = player->charid;
    const CCharEntity* player = zoneutils::GetChar(charid);
    if (player == nullptr) { return 0; }
    player = getMercyPlayer(player);
    charid = player->id;


    //for (uint32 i = 0; i < d->Items.size(); i++)
    for (uint32 i = 0; i < rates.size(); i++)
    {
        totalObtained += getNumObtainedFromGroup(type, charid, dropid, igroup, rates[i].first);
    }
    double sumChance = 0;
    for (const auto& p : rates) { sumChance += p.second; }

    for (uint32 i = 0; i < rates.size(); i++)
    {
        double v = (double)getNumObtainedFromGroup(type, charid, dropid, igroup, rates[i].first)
            / totalObtained / rates[i].second / sumChance;
        if (feq(v, vmin))
        {
            ieq.push_back(i);
        }
        else if (v < vmin)
        {
            ieq.clear();
            ieq.push_back(i);
            vmin = v;
            //imin = i;
        }
    }
    size_t ir = ieq[xirand::GetRandomNumber(ieq.size())];
    uint16 itemid = rates[ir].first;
    uint32 obtained = getNumObtainedFromGroup(type, charid, dropid, igroup, itemid);
    setNumObtainedFromGroup(type, charid, dropid, igroup, rates[ir].first, obtained + 1);
    return itemid;
}

uint32 Deduplicate(uint8 type, uint32 charid, uint32 dropid, uint8 igroup, DropGroup_t const& group)
{
    TracyZoneScoped;
    std::vector<std::pair<uint16, uint16>> rates;
    for (const DropItem_t& item : group.Items)
    {
        rates.push_back({item.ItemID, item.DropRate});
    }
    return Deduplicate(type, charid, dropid, igroup, rates);
}

uint32 Deduplicate(uint8 type, const CCharEntity* player, uint32 dropid, uint8 igroup, const std::vector<std::pair<uint16, uint16>>& rates)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    return Deduplicate(type, charid, dropid, igroup, rates);
}

// uint32 Deduplicate(uint8 type, const CCharEntity* player, uint32 dropid, uint8 igroup, const DropGroup_t& group)
// {
//     player = getMercyPlayer(player);
//     auto charid = player->id;
//     return Deduplicate(type, charid, dropid, igroup, group);
// }

uint32 Deduplicate(uint8 type, const CCharEntity* player, uint32 dropid, uint8 igroup, DropGroup_t const& group)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    return Deduplicate(type, charid, dropid, igroup, group);
}

bool ClearPlayer(const CCharEntity* player)
{
    TracyZoneScoped;
    player = getMercyPlayer(player);
    auto charid = player->id;
    return ClearPlayer(charid);
}

bool ClearPlayer(uint32 charid)
{
    TracyZoneScoped;
    //time_t now = time(nullptr);
    //ShowDebug(fmt::format("mercy::ClearAll({})", charid));
    bool ret = true;
    //if (sql->Query("DELETE FROM mercy_synth  WHERE charid=%d;", charid) != SQL_SUCCESS) { ShowError("Failed to clear mercy_item"); ret = false; }
    //if (sql->Query("DELETE FROM mercy_group WHERE charid=%d;", charid) != SQL_SUCCESS) { ShowError("Failed to clear mercy_group"); ret = false; }
    //if (sql->Query("DELETE FROM mercy_dedup WHERE charid=%d;", charid) != SQL_SUCCESS) { ShowError("Failed to clear mercy_dedup"); ret = false; }

    for (auto it = synthCache.begin(); it != synthCache.end();)
    {
        if (it->first.charid == charid)
        {
            auto itcp = it;
            it++;
            synthCache.erase(itcp);
            //ShowDebug(fmt::format("Clearing item progress for charid={}, itemid={}, qty={}", it->first.charid, it->first.itemid, it->first.qty));
            //it->second.dirty = true;
            //it->second.progress = 0;
            //it->second.lastUpdate = now;
        }
        else { it++; }
    }
    for (auto it = groupCache.begin(); it != groupCache.end();)
    {
        if (it->first.charid == charid)
        {
            auto itcp = it;
            it++;
            groupCache.erase(itcp);
            //ShowDebug(fmt::format("Clearing group progress for charid={}, dropid={}, igroup={}", it->first.charid, it->first.dropid, it->first.iGroup));
            //it->second.dirty = true;
            //it->second.progress = 0;
            //it->second.lastUpdate = now;
        }
        else { it++; }
    }
    for (auto it = dedupCache.begin(); it != dedupCache.end();)
    {
        if (it->first.charid == charid)
        {
            auto itcp = it;
            it++;
            dedupCache.erase(itcp);
            //ShowDebug(fmt::format("Clearing dedup progress for charid={}, dropid={}, itemid={}, type={}, igroup={}", it->first.charid, it->first.dropid, it->first.itemid, it->first.type, it->first.igroup));
            //it->second.dirty = true;
            //it->second.obtained = 0;
            //it->second.lastUpdate = now;
        }
        else { it++; }
    }

    return ret;
}


} // namespace mercy

