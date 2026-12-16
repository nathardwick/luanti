// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2013 sapier
// Copyright (C) 2025 grorp

#include "l_menu_common.h"

#include "client/renderingengine.h"
#include "client/shadows/dynamicshadowsrender.h"
#include "gettext.h"
#include "lua_api/l_internal.h"
#include "util/string.h"


int ModApiMenuCommon::l_gettext(lua_State *L)
{
	const char *srctext = luaL_checkstring(L, 1);
	const char *text = *srctext ? gettext(srctext) : "";
	lua_pushstring(L, text);

	return 1;
}


int ModApiMenuCommon::l_get_active_driver(lua_State *L)
{
	auto drivertype = RenderingEngine::get_video_driver()->getDriverType();
	lua_pushstring(L, RenderingEngine::getVideoDriverInfo(drivertype).name.c_str());
	return 1;
}


int ModApiMenuCommon::l_driver_supports_shadows(lua_State *L)
{
	auto *device = RenderingEngine::get_raw_device();
	lua_pushboolean(L, ShadowRenderer::isSupported(device->getVideoDriver()));
	return 1;
}


int ModApiMenuCommon::l_irrlicht_device_supports_touch(lua_State *L)
{
	lua_pushboolean(L, RenderingEngine::get_raw_device()->supportsTouchEvents());
	return 1;
}


// ShedCraft: a key setting can be a combo, keys joined with "+" (Ctrl+Z).
// Each key is normalised or described on its own and joined again.
static std::string each_key_of_combo(const std::string &keystr, bool names)
{
	std::string out;
	for (const auto &part : str_split(keystr, '+')) {
		KeyPress kp(part);
		if (!out.empty())
			out += "+";
		out += names ? kp.name() : kp.sym();
	}
	return out;
}


int ModApiMenuCommon::l_normalize_keycode(lua_State *L)
{
	auto keystr = luaL_checkstring(L, 1);
	lua_pushstring(L, each_key_of_combo(keystr, false).c_str());
	return 1;
}


int ModApiMenuCommon::l_get_key_description(lua_State *L)
{
	const char *keystr = luaL_checkstring(L, 1);
	lua_pushstring(L, each_key_of_combo(keystr, true).c_str());
	return 1;
}


void ModApiMenuCommon::Initialize(lua_State *L, int top)
{
	API_FCT(gettext);
	API_FCT(get_active_driver);
	API_FCT(driver_supports_shadows);
	API_FCT(irrlicht_device_supports_touch);
	API_FCT(normalize_keycode);
	API_FCT(get_key_description);
}


void ModApiMenuCommon::InitializeAsync(lua_State *L, int top)
{
	API_FCT(gettext);
}
