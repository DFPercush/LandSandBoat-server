-----------------------------------
-- Area: Selbina
--  NPC: Melyon
-- Starts and Finishes Quest: Only the Best (R)
-- Involved in Quest: Riding on the Clouds
-- !pos 25 -6 6 248
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrade = function(player, npc, trade)
    if player:getQuestStatus(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.ONLY_THE_BEST) ~= xi.questStatus.QUEST_AVAILABLE then
        if npcUtil.tradeHas(trade, { { 4366, 95 } }) then -- La Theine Cabbage x5
            player:setVar("OnlyTheBest_mul", 95/5 )
            player:startEvent(62, 0, 4366)
        elseif npcUtil.tradeHas(trade, { { 4366, 10 } }) then -- La Theine Cabbage x5
            player:setVar("OnlyTheBest_mul", 10/5 )
            player:startEvent(62, 0, 4366)
        elseif npcUtil.tradeHas(trade, { { 4366, 5 } }) then -- La Theine Cabbage x5
            player:startEvent(62, 0, 4366)
        elseif npcUtil.tradeHas(trade, {{629, 96}}) then
            player:setVar("OnlyTheBest_mul", 96/3 )
            player:startEvent(63, 0, 629)
        elseif npcUtil.tradeHas(trade, {{629, 12}}) then
            player:setVar("OnlyTheBest_mul", 12/3 )
            player:startEvent(63, 0, 629)
        elseif npcUtil.tradeHas(trade, { { 629, 3 } }) then -- Millioncorn x3
            player:startEvent(63, 0, 629)
        elseif npcUtil.tradeHas(trade, {{xi.item.CLUMP_OF_BOYAHDA_MOSS, 96}}) then -- Boyahda Moss x1
            player:setVar("OnlyTheBest_mul", 96 )
            player:startEvent(64, 0, xi.item.CLUMP_OF_BOYAHDA_MOSS)
        elseif npcUtil.tradeHas(trade, {{xi.item.CLUMP_OF_BOYAHDA_MOSS, 12}}) then -- Boyahda Moss x1
            player:setVar("OnlyTheBest_mul", 12 )
            player:startEvent(64, 0, xi.item.CLUMP_OF_BOYAHDA_MOSS)
        elseif npcUtil.tradeHas(trade, xi.item.CLUMP_OF_BOYAHDA_MOSS) then -- Boyahda Moss x1
            player:startEvent(64, 0, xi.item.CLUMP_OF_BOYAHDA_MOSS)
        end
    end
end

entity.onTrigger = function(player, npc)
    if player:getQuestStatus(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.ONLY_THE_BEST) == xi.questStatus.QUEST_AVAILABLE then
        player:startEvent(60, 4366, 629, xi.item.CLUMP_OF_BOYAHDA_MOSS) -- Start quest "Only the Best"
    else
        player:startEvent(61, 4366, 629, xi.item.CLUMP_OF_BOYAHDA_MOSS) -- During & after completed quest "Only the Best"
    end
end

entity.onEventFinish = function(player, csid, option, npc)
    local mul = player:getVar("OnlyTheBest_mul") or 1
    if mul < 1 then mul = 1 end
    if csid == 60 and option == 10 then
        player:addQuest(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.ONLY_THE_BEST)
    elseif csid == 62 and option == 11 then
        npcUtil.giveCurrency(player, 'gil', 100 * mul)
        player:addFame(xi.fameArea.BASTOK, 10 * mul)
        player:addFame(xi.fameArea.SANDORIA, 10 * mul)
        player:addFame(xi.fameArea.JEUNO, 10 * mul)
        player:completeQuest(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.ONLY_THE_BEST)
        player:confirmTrade()
    elseif csid == 63 and option == 12 then
        npcUtil.giveCurrency(player, 'gil', 120 * mul)
        player:addFame(xi.fameArea.BASTOK, 20 * mul)
        player:addFame(xi.fameArea.SANDORIA, 20 * mul)
        player:addFame(xi.fameArea.JEUNO, 20 * mul)
        player:completeQuest(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.ONLY_THE_BEST)
        player:confirmTrade()
    elseif csid == 64 and option == 13 then
        npcUtil.giveCurrency(player, 'gil', 600 * mul)
        player:addFame(xi.fameArea.BASTOK, 30 * mul)
        player:addFame(xi.fameArea.SANDORIA, 30 * mul)
        player:addFame(xi.fameArea.JEUNO, 30 * mul)
        player:completeQuest(xi.questLog.OTHER_AREAS, xi.quest.id.otherAreas.ONLY_THE_BEST)
        player:confirmTrade()
    end
    player:setVar("OnlyTheBest_mul", 0)
end

return entity
