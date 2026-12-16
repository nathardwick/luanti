-- Luanti
-- SPDX-License-Identifier: LGPL-2.1-or-later

-- These colors are used by the main menu and the settings menu
mt_color_grey  = "#AAAAAA"
mt_color_blue  = "#6389FF"
mt_color_lightblue  = "#99CCFF"
mt_color_green = "#72FF63"
mt_color_dark_green = "#25C191"
mt_color_orange  = "#FF8800"
mt_color_red = "#FF3300"

-- ShedCraft: a key can be a combo, keys joined with "+". Two combos are
-- equal when they hold the same keys, in any order.
local function sorted_combo(k)
	local keys = core.normalize_keycode(k):split("+")
	table.sort(keys)
	return table.concat(keys, "+")
end

function core.are_keycodes_equal(k1, k2)
	return sorted_combo(k1) == sorted_combo(k2)
end
