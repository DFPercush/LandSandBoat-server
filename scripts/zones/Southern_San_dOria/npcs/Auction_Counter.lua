-----------------------------------
-- Area: Southern San d'Oria
--  NPC: Auction Counter
-----------------------------------
require('scripts/quests/tutorial')
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    xi.tutorial.onAuctionTrigger(player)
    player:sendMenu(xi.menuType.AUCTION)
end

entity.onTrade = function(player, npc, trade)
    DonateAuctionItems(player, trade)
end

return entity
