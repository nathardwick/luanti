// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later

// ShedCraft: a game's own action, registered with core.register_key_action.
// The server sends the list to each player (TOCLIENT_KEY_ACTIONS); the
// player's client reads the action's key from the setting
// "keymap_game_<name>", which starts as the action's default.

#pragma once

#include <set>
#include <string>
#include "irrlichttypes.h"
#include <vector>

struct KeyAction
{
	std::string name;        // the action's name, such as "shed_undo"
	std::string description; // shown in Settings, Controls
	std::string default_keys; // a key setting's value: alternatives joined
	                          // with "|", a combo's keys with "+"
	bool in_windows = false;  // its keyboard keys reach the game while a
	                          // window is open (not while typing)
	std::vector<std::string> shares_keys_with; // Luanti's own key settings
	                          // it may share a key with, without a warning
};

/*
	ShedCraft: which of the game's actions the keys held down press, and which
	held keys they take away from Luanti's own controls. Shared by the
	player's client (src/client/inputhandler.cpp) and Lua
	(core.get_held_key_actions, for games and the tests).

	bindings: each action's name and its key setting (alternatives joined
	with "|", a combo's keys with "+", by stored name).
	held: the stored names of the keys held down.

	The rules:
	1. An action is pressed when all the keys of one of its combos are held.
	2. Only the most specific: a combo that's part of a bigger held combo
	   (Ctrl+Z inside Ctrl+Shift+Z) doesn't press its action.
	3. The keys of a pressed combo of two or more keys are taken: they don't
	   also do their Luanti jobs (Ctrl+Z doesn't press Zoom). An action on a
	   single key takes nothing, so that key does both.
*/
struct HeldKeyActions
{
	std::set<std::string> actions;    // the actions pressed
	std::set<std::string> taken_keys; // the keys taken from Luanti
};

HeldKeyActions work_out_held_key_actions(
		const std::vector<std::pair<std::string, std::string>> &bindings,
		const std::set<std::string> &held);

// What a key event from the client is about (TOSERVER_KEY_EVENT)
enum KeyEventKind : u8
{
	KEY_EVENT_KEY = 0,    // a key or mouse button, by its stored name
	KEY_EVENT_ACTION = 1, // one of the game's actions, by its name
};

// ShedCraft: one key or action going down or up, on its way to the server
struct GameKeyEvent
{
	KeyEventKind kind;
	std::string name;
	bool down;
};
