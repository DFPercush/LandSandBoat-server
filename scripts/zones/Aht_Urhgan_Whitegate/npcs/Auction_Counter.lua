-----------------------------------
-- Area: Aht Urhgan Whitegate
--  NPC: Auction Counter
-----------------------------------
---@type TNpcEntity
local entity = {}

entity.onTrigger = function(player, npc)
    player:sendMenu(xi.menuType.AUCTION)
end

entity.onTrade = function(player, npc, trade)
    DonateAuctionItems(player, trade)
end

return entity
