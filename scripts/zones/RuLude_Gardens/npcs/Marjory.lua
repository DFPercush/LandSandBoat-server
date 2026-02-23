-----------------------------------
-- Area: Kazham
--  NPC: Ghemi Senterilo
-- Standard Merchant NPC
-----------------------------------
local ID = require("scripts/zones/RuLude_Gardens/IDs")
require("scripts/globals/shop")
-----------------------------------
local entity = {}


local stock =
{
    -- crystal clusters
    {4104, 1},
    {4105, 1},
    {4106, 1},
    {4107, 1},
    {4108, 1},
    {4109, 1},
    {4110, 1},
    {4111, 1},
}

entity.onTrade = function(player, npc, trade)
    xi.shop.general(player, stock)
end

entity.onTrigger = function(player, npc)
    xi.shop.general(player, stock)
end

entity.onEventUpdate = function(player, csid, option)
end

entity.onEventFinish = function(player, csid, option)
    player:printToPlayer(csid ..", " .. option)
    xi.shop.general(player, stock)
end

return entity
