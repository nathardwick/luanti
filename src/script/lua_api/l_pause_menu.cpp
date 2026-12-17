// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2025 grorp

#include "l_pause_menu.h"
#include "client/keycode.h"
#include "gui/mainmenumanager.h"
#include "lua_api/l_internal.h"
#include "client/client.h"


int ModApiPauseMenu::l_show_touchscreen_layout(lua_State *L)
{
	g_gamecallback->touchscreenLayout();
	return 0;
}


int ModApiPauseMenu::l_is_internal_server(lua_State *L)
{
	lua_pushboolean(L, getClient(L)->m_internal_server);
	return 1;
}


// ShedCraft: get_key_actions(), the game's own actions, for Settings, Controls
int ModApiPauseMenu::l_get_key_actions(lua_State *L)
{
	const auto &actions = getClient(L)->getKeyActions();
	lua_createtable(L, actions.size(), 0);
	int i = 1;
	for (const auto &action : actions) {
		lua_createtable(L, 0, 4);
		lua_pushstring(L, action.name.c_str());
		lua_setfield(L, -2, "name");
		lua_pushstring(L, action.description.c_str());
		lua_setfield(L, -2, "description");
		lua_pushstring(L, action.default_keys.c_str());
		lua_setfield(L, -2, "default");
		lua_createtable(L, action.shares_keys_with.size(), 0);
		int j = 1;
		for (const auto &setting : action.shares_keys_with) {
			lua_pushstring(L, setting.c_str());
			lua_rawseti(L, -2, j++);
		}
		lua_setfield(L, -2, "shares_keys_with");
		lua_rawseti(L, -2, i++);
	}
	return 1;
}


void ModApiPauseMenu::Initialize(lua_State *L, int top)
{
	API_FCT(show_touchscreen_layout);
	API_FCT(is_internal_server);
	API_FCT(get_key_actions);
}
