-- Luanti
-- SPDX-License-Identifier: LGPL-2.1-or-later

local builtin_shared = ...

--[[
ShedCraft engine 2: keys for the game.

The player's client tells the server about every keyboard key and mouse button
that goes down or up while the game has focus (no window or chat open), and
about each of the game's own actions whose key or combo is held, or no longer
is. An action registered with in_windows = true is also pressed and let go
while a window is open, by keyboard keys only; while a text box has focus,
only by Shift, Ctrl, Alt and Super, which type nothing by themselves. The engine calls core.on_key_event below for each.

	core.register_key_action(name, def)  an action shown in Settings, Controls
	core.register_on_key(function(player, key, down))
	core.is_key_down(player, key)
	core.is_action_down(player, name)
	core.get_key_name(stored_name)

Keys go by plain names: "A" to "Z", "0" to "9", "F1" to "F12", "Ctrl",
"Shift", "Alt", "Tab" and the rest in the table below. "Ctrl", "Shift" and
"Alt" are either one of the pair. A key not in the table goes by Luanti's
stored name for it, such as "SYSTEM_SCANCODE_100".

The mouse wheel is "Wheel Up" (rolled away from the player) and "Wheel Down".
Each notch is a key that goes down and straight back up, so an action can be
"Wheel Up" or a combo such as "Alt+Wheel Up". While an action uses the wheel
with the keys held, the wheel doesn't change the hotbar slot.
]]

-- Luanti stores a key by its SDL scancode, and a mouse button by its number.
local plain_name_of = {}  -- stored name -> plain name
local stored_names_of = {} -- plain name in lower case -> its stored names

local function add_key(plain, ...)
	stored_names_of[plain:lower()] = {...}
	for _, stored in ipairs({...}) do
		plain_name_of[stored] = plain
	end
end

local function scancode(n)
	return "SYSTEM_SCANCODE_" .. n
end

for i = 0, 25 do -- A to Z are scancodes 4 to 29
	add_key(string.char(65 + i), scancode(4 + i))
end
for i = 1, 9 do -- 1 to 9 are 30 to 38, and 0 is 39
	add_key(tostring(i), scancode(29 + i))
end
add_key("0", scancode(39))
for i = 1, 12 do -- F1 to F12 are 58 to 69
	add_key("F" .. i, scancode(57 + i))
end
add_key("Enter", scancode(40))
add_key("Esc", scancode(41))
add_key("Backspace", scancode(42))
add_key("Tab", scancode(43))
add_key("Space", scancode(44))
add_key("-", scancode(45))
add_key("=", scancode(46))
add_key("[", scancode(47))
add_key("]", scancode(48))
add_key("\\", scancode(49))
add_key(";", scancode(51))
add_key("'", scancode(52))
add_key("`", scancode(53))
add_key(",", scancode(54))
add_key(".", scancode(55))
add_key("/", scancode(56))
add_key("Caps Lock", scancode(57))
add_key("Insert", scancode(73))
add_key("Home", scancode(74))
add_key("Page Up", scancode(75))
add_key("Delete", scancode(76))
add_key("End", scancode(77))
add_key("Page Down", scancode(78))
add_key("Right", scancode(79))
add_key("Left", scancode(80))
add_key("Down", scancode(81))
add_key("Up", scancode(82))
-- The left one of each pair comes first: it's the one a default uses.
add_key("Ctrl", scancode(224), scancode(228))
add_key("Shift", scancode(225), scancode(229))
add_key("Alt", scancode(226), scancode(230))
add_key("Super", scancode(227), scancode(231)) -- Windows or Command
add_key("Left mouse", "MOUSE_BUTTON_1")
add_key("Middle mouse", "MOUSE_BUTTON_2")
add_key("Right mouse", "MOUSE_BUTTON_3")
add_key("Mouse 4", "MOUSE_BUTTON_4")
add_key("Mouse 5", "MOUSE_BUTTON_5")
-- One notch of the mouse wheel: a key that goes down and straight back up.
add_key("Wheel Up", "MOUSE_WHEEL_UP")
add_key("Wheel Down", "MOUSE_WHEEL_DOWN")

-- A key's plain name, or its stored name when it has none.
function core.get_key_name(stored)
	return plain_name_of[stored] or stored
end

-- The stored names a key can be: one plain name, or one stored name.
local function stored_names(key)
	return stored_names_of[key:lower()] or {key}
end

-- Turns "Ctrl+Z|F5" into the stored names Luanti's settings use.
local function to_setting(keys)
	local alternatives = {}
	for _, combo in ipairs(keys:split("|")) do
		local parts = {}
		for _, key in ipairs(combo:split("+")) do
			local names = stored_names_of[key:lower()]
			if not names and not key:find("^SYSTEM_SCANCODE_%d+$") and
					not key:find("^MOUSE_BUTTON_%d+$") and
					not key:find("^MOUSE_WHEEL_[UPDOWN]+$") then
				error("Unknown key \"" .. key .. "\" in \"" .. keys .. "\"", 3)
			end
			parts[#parts + 1] = names and names[1] or key
		end
		alternatives[#alternatives + 1] = table.concat(parts, "+")
	end
	return table.concat(alternatives, "|")
end

-- The game's actions, by name, and in the order registered (for Settings)
core.registered_key_actions = {}
local action_list = {}

function core.register_key_action(name, def)
	assert(type(name) == "string" and name:find("^[%w_]+$"),
		"A key action's name is letters, digits and _ only")
	assert(type(def) == "table", "A key action needs a definition table")
	assert(not core.registered_key_actions[name],
		"Key action \"" .. name .. "\" is registered already")
	def.name = name
	def.description = def.description or name
	def.default = def.default or ""
	def.default_setting = to_setting(def.default)
	-- Luanti's own controls it may share a key with, by their names in
	-- Settings without "keymap_" ("sneak"): Settings doesn't warn about those.
	local shares = {}
	for _, control in ipairs(def.shares_keys_with or {}) do
		assert(type(control) == "string" and control:find("^[%w_]+$"),
			"shares_keys_with lists Luanti's controls, such as \"sneak\"")
		shares[#shares + 1] = "keymap_" .. control
	end
	core.registered_key_actions[name] = def
	action_list[#action_list + 1] = {
		name = name,
		description = def.description,
		default = def.default_setting,
		in_windows = def.in_windows == true,
		shares_keys_with = shares,
	}
end

core.registered_on_key, core.register_on_key = builtin_shared.make_registration()

-- What each player is holding: stored names, and action names
local keys_down = {}
local actions_down = {}

function core.is_key_down(player, key)
	local held = keys_down[player:get_player_name()]
	if not held then
		return false
	end
	for _, stored in ipairs(stored_names(key)) do
		if held[stored] then
			return true
		end
	end
	return false
end

function core.is_action_down(player, name)
	local held = actions_down[player:get_player_name()]
	return held ~= nil and held[name] == true
end

-- Called by the engine for each key event from a player's client.
-- A key let go that wasn't pressed (pressed while a window was open) is
-- ignored, and so is a press of a key already held.
function core.on_key_event(player, kind, name, down)
	local player_name = player:get_player_name()
	if kind == "key" then
		local held = keys_down[player_name] or {}
		keys_down[player_name] = held
		if (held[name] == true) == down then
			return
		end
		held[name] = down or nil
		local key = core.get_key_name(name)
		for _, func in ipairs(core.registered_on_key) do
			func(player, key, down)
		end
	elseif kind == "action" then
		local def = core.registered_key_actions[name]
		if not def then
			return
		end
		local held = actions_down[player_name] or {}
		actions_down[player_name] = held
		if (held[name] == true) == down then
			return
		end
		held[name] = down or nil
		local func = down and def.on_press or def.on_release
		if func then
			func(player)
		end
	end
end

-- Each player who joins is sent the game's actions. The list is sent even
-- when empty: it's what tells their client to send key events at all.
core.register_on_joinplayer(function(player)
	if player.set_key_actions then
		player:set_key_actions(action_list)
	end
end)

core.register_on_leaveplayer(function(player)
	local player_name = player:get_player_name()
	keys_down[player_name] = nil
	actions_down[player_name] = nil
end)
