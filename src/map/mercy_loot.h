#include <optional>
#include "common/cbasetypes.h"
#include "utils/itemutils.h"
#include "utils/serverutils.h"
#include "common/earth_time.h"
//#include <chrono>
#include "common/task_manager.h"
#include "map/utils/synthutils.h"

namespace mercy
{

struct SynthHQResultContents
{
    uint16 itemid;
    uint8 qty;
    synthutils::SYNTHESIS_RESULT result;
};

typedef std::optional<SynthHQResultContents> SynthHQResult;

//std::optional<std::pair<uint16_t, uint8_t>>
SynthHQResult
SynthHQ(uint32_t charid, uint16 chance1);
//	uint16_t itemid1, uint8_t qty1, uint16_t chance1,
//	uint16_t itemid2 = 0, uint8_t qty2 = 0, uint16_t chance2 = 0,
//	uint16_t itemid3 = 0, uint8_t qty3 = 0, uint16_t chance3 = 0);


bool DropGroup(uint32 charid, uint16 dropid, uint16 iGroup, uint16 chance);
void ClearGroup(uint32 charid, uint16 dropid, uint16 iGroup);

bool DropItem(uint32 charid, uint16 itemid, uint16 chance);
void ClearItem(uint32 charid, uint16 itemid);
void ClearSynth(uint32 charid, uint16 itemid, uint8 qty);


//const CCharEntity* getMercyPlayer(const CCharEntity* player);
uint16 getSynthProgress(const CCharEntity* player, uint16 itemid, uint8 qty);
void setSynthProgress(const CCharEntity* player, uint16 itemid, uint8 qty, uint16 progress);
void ClearSynth(const CCharEntity* player, uint16 itemid, uint8 qty);
void ClearSynth(uint32 player, uint16 itemid, uint8 qty);

uint16 getItemProgress(const CCharEntity* player, uint16 itemid);
void setItemProgress(const CCharEntity* player, uint16 itemid, uint16 progress);
void ClearItem(const CCharEntity* player, uint16 itemid);
void ClearItem(uint32 charid, uint16 itemid);

//std::optional<std::pair<uint16_t, uint8_t>>
SynthHQResult
SynthHQ(const CCharEntity* player, uint16 chance1);
//	uint16_t itemid1, uint8_t qty1, uint16_t chance1,
//	uint16_t itemid2, uint8_t qty2, uint16_t chance2,
//	uint16_t itemid3, uint8_t qty3, uint16_t chance3);



void setGroupProgress(const CCharEntity* player, uint16 dropid, uint16 iGroup, uint16 progress);
uint16 getGroupProgress(const CCharEntity* player, uint16 dropid, uint16 iGroup);
bool DropGroup(const CCharEntity* player, uint16 dropid, uint16 iGroup, uint16 chance);
void ClearGroup(const CCharEntity* player, uint16 dropid, uint16 iGroup);
bool DropItem(const CCharEntity* player, uint16 itemid, uint16 chance);
void ClearItem(const CCharEntity* player, uint16 itemid, uint8 qty);

uint32 Deduplicate(uint8 type, uint32 charid, uint32 dropid, uint8 igroup, const std::vector<std::pair<uint16, uint16>>& rates);
uint32 Deduplicate(uint8 type, uint32 charid, uint32 dropid, uint8 igroup, DropGroup_t const& group);
//uint32 Deduplicate(uint8 type, const CCharEntity* player, uint32 dropid, uint8 igroup, const DropGroup_t& group);
uint32 Deduplicate(uint8 type, const CCharEntity* player, uint32 dropid, uint8 igroup, DropGroup_t const& group);


//int32 PersistProgressCache(std::chrono::system_clock::time_point tick, CTaskManager::CTask* PTask);
int32 PersistProgressCache(timer::time_point tick, CTaskManager::CTask* PTask);

bool load();
int32 save(timer::time_point tick, CTaskManager::CTask* PTask);
int32 save();

enum DEDUP_TYPE
{
    DEDUP_MOB = 0,
    DEDUP_BCNM = 1,
};


//uint32 Deduplicate(uint8 type, uint32 charid, uint32 dropid, uint8 igroup, const std::vector<std::pair<uint16, uint16>>& rates);
//uint32 Deduplicate(uint8 dup_type, CCharEntity* player, const DropGroup_t& group);

bool ClearPlayer(uint32 charid);
bool ClearPlayer(const CCharEntity* player);

} // namespace mercy

