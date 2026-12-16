// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later

// ShedCraft: a game's own action, registered with core.register_key_action.
// The server sends the list to each player (TOCLIENT_KEY_ACTIONS); the
// player's client reads the action's key from the setting
// "keymap_game_<name>", which starts as the action's default.

#pragma once

#include <string>
#include "irrlichttypes.h"
#include <vector>

struct KeyAction
{
	std::string name;        // the action's name, such as "shed_undo"
	std::string description; // shown in Settings, Controls
	std::string default_keys; // a key setting's value: alternatives joined
	                          // with "|", a combo's keys with "+"
};

// What a key event from the client is about (TOSERVER_KEY_EVENT)
enum KeyEventKind : u8
{
	KEY_EVENT_KEY = 0,    // a key or mouse button, by its stored name
	KEY_EVENT_ACTION = 1, // one of the game's actions, by its name
};
