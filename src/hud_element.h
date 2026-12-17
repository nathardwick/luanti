// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2010-2013 kwolekr, Ryan Kwolek <kwolekr@minetest.net>
// Copyright (C) 2017 red-001 <red-001@outlook.ie>

#pragma once

#include "irrlichttypes_bloated.h"
#include <string>
#include <sstream>
#include "util/enum_string.h"

#define HUD_DIR_LEFT_RIGHT 0
#define HUD_DIR_RIGHT_LEFT 1
#define HUD_DIR_TOP_BOTTOM 2
#define HUD_DIR_BOTTOM_TOP 3

#define HUD_CORNER_UPPER  0
#define HUD_CORNER_LOWER  1
#define HUD_CORNER_CENTER 2

#define HUD_STYLE_BOLD   1
#define HUD_STYLE_ITALIC 2
#define HUD_STYLE_MONO   4

// Note that these visibility flags do not determine if the hud items are
// actually drawn, but rather, whether to draw the item should the rest
// of the game state permit it.
#define HUD_FLAG_HOTBAR_VISIBLE        (1 << 0)
#define HUD_FLAG_HEALTHBAR_VISIBLE     (1 << 1)
#define HUD_FLAG_CROSSHAIR_VISIBLE     (1 << 2)
#define HUD_FLAG_WIELDITEM_VISIBLE     (1 << 3)
#define HUD_FLAG_BREATHBAR_VISIBLE     (1 << 4)
#define HUD_FLAG_MINIMAP_VISIBLE       (1 << 5)
#define HUD_FLAG_MINIMAP_RADAR_VISIBLE (1 << 6)
#define HUD_FLAG_BASIC_DEBUG           (1 << 7)
#define HUD_FLAG_CHAT_VISIBLE          (1 << 8)
// ShedCraft engine 2: items in the group short_tooltip show their whole
// description in a window's tooltip, not only their short description
#define HUD_FLAG_FULL_TOOLTIPS         (1 << 9)

#define HUD_PARAM_HOTBAR_ITEMCOUNT 1
#define HUD_PARAM_HOTBAR_IMAGE 2
#define HUD_PARAM_HOTBAR_SELECTED_IMAGE 3
// ShedCraft: where the chat goes (player:set_chat_layout). An older client
// ignores a param it doesn't know.
#define HUD_PARAM_CHAT_LAYOUT 4

// ShedCraft: where a game puts the chat (player:set_chat_layout). Placed
// like a HUD element: a point on the screen (position, fractions of the
// screen), moved by offset (HUD pixels, scaled like the HUD), with the
// chat box to one side of it (alignment: -1 left of or above the point,
// 0 centred on it, 1 right of or below it). The box is as wide as the
// screen allows on that side, or width (a fraction of the screen's width)
// if that's less. Not set: Luanti's own place, top left.
struct ChatLayout
{
	bool set = false;
	v2f position{0.0f, 0.0f};
	v2f alignment{1.0f, 1.0f};
	v2f offset{10.0f, 5.0f};
	f32 width = 0.0f;

	// As sent to the client: empty when not set.
	std::string serialize() const
	{
		if (!set)
			return "";
		std::ostringstream os;
		os << position.X << " " << position.Y << " " << alignment.X << " "
			<< alignment.Y << " " << offset.X << " " << offset.Y << " " << width;
		return os.str();
	}

	static ChatLayout deSerialize(const std::string &value)
	{
		ChatLayout layout;
		if (value.empty())
			return layout;
		std::istringstream is(value);
		is >> layout.position.X >> layout.position.Y >> layout.alignment.X
			>> layout.alignment.Y >> layout.offset.X >> layout.offset.Y >> layout.width;
		layout.set = !is.fail();
		return is.fail() ? ChatLayout() : layout;
	}
};

#define HUD_HOTBAR_ITEMCOUNT_DEFAULT 8
#define HUD_HOTBAR_ITEMCOUNT_MAX     32

#define HOTBAR_IMAGE_SIZE 48

enum HudElementType {
	HUD_ELEM_IMAGE     = 0,
	HUD_ELEM_TEXT      = 1,
	HUD_ELEM_STATBAR   = 2,
	HUD_ELEM_INVENTORY = 3,
	HUD_ELEM_WAYPOINT  = 4,
	HUD_ELEM_IMAGE_WAYPOINT = 5,
	HUD_ELEM_COMPASS   = 6,
	HUD_ELEM_MINIMAP   = 7,
	HUD_ELEM_HOTBAR    = 8,
};

enum HudElementStat : u8 {
	HUD_STAT_POS = 0,
	HUD_STAT_NAME,
	HUD_STAT_SCALE,
	HUD_STAT_TEXT,
	HUD_STAT_NUMBER,
	HUD_STAT_ITEM,
	HUD_STAT_DIR,
	HUD_STAT_ALIGN,
	HUD_STAT_OFFSET,
	HUD_STAT_WORLD_POS,
	HUD_STAT_SIZE,
	HUD_STAT_Z_INDEX,
	HUD_STAT_TEXT2,
	HUD_STAT_STYLE,
	HUD_STAT_HIDEABLE,
	HudElementStat_END // Dummy for validity check
};

enum HudCompassDir {
	HUD_COMPASS_ROTATE = 0,
	HUD_COMPASS_ROTATE_REVERSE,
	HUD_COMPASS_TRANSLATE,
	HUD_COMPASS_TRANSLATE_REVERSE,
};

struct HudElement {
	HudElementType type;
	v2f pos;
	std::string name;
	v2f scale;
	std::string text;
	u32 number;
	u32 item;
	u32 dir;
	v2f align;
	v2f offset;
	v3f world_pos;
	v2f size; // Either pixel size (int) or fractional scaling of text (float)
	s16 z_index = 0;
	std::string text2;
	u32 style;
	bool hideable = true;
};

extern const EnumString es_HudElementType[];
extern const EnumString es_HudElementStat[];
extern const EnumString es_HudBuiltinElement[];

// Minimap stuff

enum MinimapType {
	MINIMAP_TYPE_OFF,
	MINIMAP_TYPE_SURFACE,
	MINIMAP_TYPE_RADAR,
	MINIMAP_TYPE_TEXTURE,
};

