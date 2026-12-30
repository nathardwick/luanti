// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later

// ShedCraft: map[], map_tile[], map_marker[] and map_menu[].
//
// A map the player drags with the left button and zooms with the mouse
// wheel, all on their own computer, so it moves at the frame rate with no
// waiting for the server. The server gives it pictures ("tiles") placed at
// block coordinates, and hears back only what matters:
//
//   CLICK:<x>,<z>                 a left click that didn't drag
//   VIEW:<x>,<z>,<zoom>           where the view settled after a drag or zoom
//   HOVER:<x>,<z>                 the pointer resting on a block
//   MENU:<item>,<x>,<z>           a right-click menu choice (item from 1)
//   AREA:<x1>,<z1>,<x2>,<z2>      a box drawn with the right button
//
// North (+z) is up. Zoom is screen pixels per block.

#pragma once

#include <IGUIElement.h>
#include <IGUIEnvironment.h>
#include <functional>
#include <string>
#include <vector>
#include "irrlichttypes_bloated.h"

class ISimpleTextureSource;

namespace video { class ITexture; }

class GUIMap : public gui::IGUIElement
{
public:
	GUIMap(gui::IGUIEnvironment *env, gui::IGUIElement *parent, s32 id,
			const core::rect<s32> &rect, ISimpleTextureSource *tsrc);

	// Where the view is: the block at the middle, and pixels per block.
	void setView(v2f centre, f32 zoom);
	v2f getCentre() const { return m_centre; }
	f32 getZoom() const { return m_zoom; } // as drawn now, mid-glide or not
	void setZoomRange(f32 most_out, f32 most_in);

	// How bright the day is, 0 (night) to 1 (day). Tiles with a light
	// picture are darkened by it, and their lamps glow through.
	void setDaylight(f32 daylight) { m_daylight = daylight; }

	// A picture covering size x size blocks, from its corner with the
	// smallest x and z. light (may be null) is the lamp light picture.
	void addTile(v2f corner, f32 size, video::ITexture *texture,
			video::ITexture *light);

	// A picture at a block, the same size on screen at every zoom.
	// turn is in degrees, anticlockwise, 0 pointing north.
	void addMarker(v2f pos, video::ITexture *texture, s32 size, f32 turn,
			const std::wstring &tooltip);

	// The right-click menu's items. With none, a right-click sends
	// MENU:0,<x>,<z>.
	void setMenu(const std::vector<std::wstring> &items) { m_menu_items = items; }

	// Called when there's something to send; the formspec reads it with
	// takeEvent().
	void setOnEvent(std::function<void()> on_event) { m_on_event = on_event; }
	std::string takeEvent();

	// Where the pointer is, for a map just made (it has had no mouse event).
	void setPointer(v2s32 pointer);

	// What the player is in the middle of: a drag, a box, a zoom still
	// gliding, an open menu. The form is drawn again whenever new tiles
	// arrive, which makes a new map, so this is handed on to it. Without it a
	// drag stopped dead each time (found on Thanks's PC, 30 December 2026).
	struct Doing {
		bool left_down = false;
		bool dragging = false;
		bool right_down = false;
		bool boxing = false;
		v2s32 press_at;
		v2f press_centre;
		f32 zoom_target = 1.0f;
		v2f anchor_screen;
		v2f anchor_block;
		bool view_changed = false;
		u64 wheel_ms = 0;
		bool menu_open = false;
		v2s32 menu_block;
		core::rect<s32> menu_rect;
	};
	const Doing &getDoing() const { return m_doing; }
	void setDoing(const Doing &doing) { m_doing = doing; }

	virtual void draw() override;
	virtual bool OnEvent(const SEvent &event) override;

private:
	struct Tile {
		v2f corner;
		f32 size;
		f32 blocks_per_pixel;
		video::ITexture *texture;
		video::ITexture *light;
	};
	struct Marker {
		v2f pos;
		video::ITexture *texture;
		s32 size;
		f32 turn;
		std::wstring tooltip;
	};

	// Turning between blocks and screen pixels.
	v2f toScreen(v2f block) const;
	v2f toBlock(v2f screen) const;
	v2s32 blockAt(v2s32 screen) const;

	void send(const std::string &event);
	void zoomBy(f32 factor, v2f anchor);
	void glide(f32 dtime);
	void drawMenu();
	s32 menuItemAt(v2s32 pos) const;

	ISimpleTextureSource *m_tsrc;
	std::vector<Tile> m_tiles;     // coarsest first
	std::vector<Marker> m_markers;
	std::vector<std::wstring> m_menu_items;
	std::function<void()> m_on_event;
	std::string m_event;

	v2f m_centre;
	f32 m_zoom = 1.0f;           // what's drawn now
	f32 m_zoom_most_out = 0.125f;
	f32 m_zoom_most_in = 50.0f;
	f32 m_daylight = 1.0f;
	u64 m_last_draw_ms = 0;

	// The drag, box, zoom or menu under way. zoom_target is where the zoom
	// glide is going, round the anchor.
	Doing m_doing;

	// The pointer.
	v2s32 m_pointer;
	bool m_pointer_inside = false;
	u64 m_pointer_still_since = 0;
	v2s32 m_hover_sent = v2s32(S32_MAX, S32_MAX);
};
