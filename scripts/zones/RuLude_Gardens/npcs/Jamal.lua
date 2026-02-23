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
    {4272, 1},   -- Dragon meat
    {5662, 1},   -- Dragon fruit
    {4274, 1},   -- Persikos
    {4273, 1},   -- Kitron
    {4370, 1},   -- Honey
    {4378, 1},   -- Selbina milk
    {18726, 1},  -- Peiste dart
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
    xi.shop.general(player, stock)
end

return entity
