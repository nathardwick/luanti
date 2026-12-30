// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later

// ShedCraft: the map element. See guiMap.h for what it sends.

#include "guiMap.h"

#include <IVideoDriver.h>
#include <IGUIFont.h>
#include <ITexture.h>
#include <S3DVertex.h>
#include <SMaterial.h>
#include <algorithm>
#include <cmath>
#include "client/fontengine.h"
#include "client/texturesource.h"
#include "porting.h"
#include "util/numeric.h"
#include "util/string.h"

// How far the pointer may move before a press counts as a drag, in pixels.
static const s32 DRAG_START = 4;
// How much one wheel notch zooms, and with Ctrl held.
static const f32 WHEEL_STEP = 1.6f;
static const f32 WHEEL_STEP_FINE = 1.15f;
// How quickly the zoom glides to where the wheel sent it: higher is faster.
static const f32 GLIDE_SPEED = 18.0f;
// How long the wheel must be still before the new view is sent, and how
// long the pointer must rest before HOVER is sent, in milliseconds.
static const u64 WHEEL_SETTLE_MS = 250;
static const u64 HOVER_REST_MS = 200;
// An outline round a box, as four thin rectangles.
static void drawOutline(video::IVideoDriver *driver, const core::rect<s32> &r,
		video::SColor colour)
{
	const v2s32 &a = r.UpperLeftCorner, &b = r.LowerRightCorner;
	driver->draw2DRectangle(colour, core::rect<s32>(a.X, a.Y, b.X, a.Y + 1));
	driver->draw2DRectangle(colour, core::rect<s32>(a.X, b.Y - 1, b.X, b.Y));
	driver->draw2DRectangle(colour, core::rect<s32>(a.X, a.Y, a.X + 1, b.Y));
	driver->draw2DRectangle(colour, core::rect<s32>(b.X - 1, a.Y, b.X, b.Y));
}

// From this zoom in, a pale square marks the block under the pointer.
static const f32 POINTER_SQUARE_ZOOM = 4.0f;
// How dark the darkest night is: the share of a tile's colour left.
static const f32 NIGHT_SHARE = 0.25f;

GUIMap::GUIMap(gui::IGUIEnvironment *env, gui::IGUIElement *parent, s32 id,
		const core::rect<s32> &rect, ISimpleTextureSource *tsrc) :
	gui::IGUIElement(gui::EGUIET_ELEMENT, env, parent, id, rect),
	m_tsrc(tsrc)
{
}

void GUIMap::setView(v2f centre, f32 zoom)
{
	m_centre = centre;
	m_doing.zoom_target = rangelim(zoom, m_zoom_most_out, m_zoom_most_in);
	m_zoom = m_doing.zoom_target;
}

void GUIMap::setZoomRange(f32 most_out, f32 most_in)
{
	if (most_out > 0.0f && most_in >= most_out) {
		m_zoom_most_out = most_out;
		m_zoom_most_in = most_in;
	}
	setView(m_centre, m_doing.zoom_target);
}

void GUIMap::addTile(v2f corner, f32 size, video::ITexture *texture,
		video::ITexture *light)
{
	if (!texture || size <= 0.0f)
		return;
	u32 width = std::max<u32>(1, texture->getOriginalSize().Width);
	Tile tile{corner, size, size / width, texture, light};
	// Coarsest first, so finer tiles are drawn over the coarser ones that
	// stand in for them while they're on their way.
	auto it = std::upper_bound(m_tiles.begin(), m_tiles.end(), tile,
		[](const Tile &a, const Tile &b) {
			return a.blocks_per_pixel > b.blocks_per_pixel;
		});
	m_tiles.insert(it, tile);
}

void GUIMap::addMarker(v2f pos, video::ITexture *texture, s32 size, f32 turn,
		const std::wstring &tooltip)
{
	if (!texture)
		return;
	m_markers.push_back(Marker{pos, texture, std::max(1, size), turn, tooltip});
}

void GUIMap::setPointer(v2s32 pointer)
{
	m_pointer = pointer;
	m_pointer_inside = AbsoluteClippingRect.isPointInside(pointer);
	m_pointer_still_since = porting::getTimeMs();
	if (m_pointer_inside)
		m_hover_sent = blockAt(pointer); // already sent before the redraw
}

std::string GUIMap::takeEvent()
{
	std::string event = m_event;
	m_event.clear();
	return event;
}

void GUIMap::send(const std::string &event)
{
	m_event = event;
	if (m_on_event)
		m_on_event();
}

v2f GUIMap::toScreen(v2f block) const
{
	v2f middle(AbsoluteRect.getCenter().X, AbsoluteRect.getCenter().Y);
	return v2f(middle.X + (block.X - m_centre.X) * m_zoom,
			middle.Y - (block.Y - m_centre.Y) * m_zoom);
}

v2f GUIMap::toBlock(v2f screen) const
{
	v2f middle(AbsoluteRect.getCenter().X, AbsoluteRect.getCenter().Y);
	return v2f(m_centre.X + (screen.X - middle.X) / m_zoom,
			m_centre.Y - (screen.Y - middle.Y) / m_zoom);
}

v2s32 GUIMap::blockAt(v2s32 screen) const
{
	v2f b = toBlock(v2f(screen.X, screen.Y));
	return v2s32(std::floor(b.X), std::floor(b.Y));
}

void GUIMap::zoomBy(f32 factor, v2f anchor)
{
	m_doing.zoom_target = rangelim(m_doing.zoom_target * factor, m_zoom_most_out, m_zoom_most_in);
	m_doing.anchor_screen = anchor;
	m_doing.anchor_block = toBlock(anchor);
	m_doing.wheel_ms = porting::getTimeMs();
	m_doing.view_changed = true;
}

// Moves the drawn zoom towards the wheel's target, keeping the block under
// the anchor (the pointer when the wheel turned) where it is on screen.
void GUIMap::glide(f32 dtime)
{
	if (m_zoom == m_doing.zoom_target)
		return;
	f32 share = std::min(1.0f, dtime * GLIDE_SPEED);
	m_zoom = m_zoom * std::pow(m_doing.zoom_target / m_zoom, share);
	if (std::fabs(m_zoom / m_doing.zoom_target - 1.0f) < 0.002f)
		m_zoom = m_doing.zoom_target;
	v2f middle(AbsoluteRect.getCenter().X, AbsoluteRect.getCenter().Y);
	m_centre.X = m_doing.anchor_block.X - (m_doing.anchor_screen.X - middle.X) / m_zoom;
	m_centre.Y = m_doing.anchor_block.Y + (m_doing.anchor_screen.Y - middle.Y) / m_zoom;
}

// Draws part of a picture into an upright box on screen, cut to clip, with
// the given colour on every corner and the given material.
static void drawClipped(video::IVideoDriver *driver, video::ITexture *texture,
		core::rect<f32> box, const core::rect<s32> &clip, video::SColor colour,
		video::E_MATERIAL_TYPE type, f32 type_param)
{
	core::rect<f32> cut = box;
	cut.clipAgainst(core::rect<f32>(clip.UpperLeftCorner.X, clip.UpperLeftCorner.Y,
			clip.LowerRightCorner.X, clip.LowerRightCorner.Y));
	if (cut.getWidth() <= 0.0f || cut.getHeight() <= 0.0f)
		return;
	f32 u0 = (cut.UpperLeftCorner.X - box.UpperLeftCorner.X) / box.getWidth();
	f32 u1 = (cut.LowerRightCorner.X - box.UpperLeftCorner.X) / box.getWidth();
	f32 v0 = (cut.UpperLeftCorner.Y - box.UpperLeftCorner.Y) / box.getHeight();
	f32 v1 = (cut.LowerRightCorner.Y - box.UpperLeftCorner.Y) / box.getHeight();

	video::S3DVertex vertices[4] = {
		video::S3DVertex(cut.UpperLeftCorner.X, cut.UpperLeftCorner.Y, 0, 0, 0, 0, colour, u0, v0),
		video::S3DVertex(cut.LowerRightCorner.X, cut.UpperLeftCorner.Y, 0, 0, 0, 0, colour, u1, v0),
		video::S3DVertex(cut.LowerRightCorner.X, cut.LowerRightCorner.Y, 0, 0, 0, 0, colour, u1, v1),
		video::S3DVertex(cut.UpperLeftCorner.X, cut.LowerRightCorner.Y, 0, 0, 0, 0, colour, u0, v1),
	};
	const u16 indices[6] = {0, 1, 2, 0, 2, 3};

	video::SMaterial material = driver->getMaterial2D();
	material.MaterialType = type;
	material.MaterialTypeParam = type_param;
	material.setTexture(0, texture);
	driver->setMaterial(material);
	driver->draw2DVertexPrimitiveList(vertices, 4, indices, 2);
}

void GUIMap::draw()
{
	if (!IsVisible)
		return;

	video::IVideoDriver *driver = Environment->getVideoDriver();
	u64 now = porting::getTimeMs();
	f32 dtime = m_last_draw_ms ? (now - m_last_draw_ms) / 1000.0f : 0.0f;
	m_last_draw_ms = now;
	glide(dtime);

	const core::rect<s32> &clip = AbsoluteClippingRect;

	// Land never seen is black.
	driver->draw2DRectangle(video::SColor(255, 0, 0, 0), AbsoluteRect, &clip);

	// The tiles, coarsest first. A level whose pixels would be much smaller
	// than a screen pixel is left out (the coarser one shows instead), so the
	// map doesn't shimmer when zoomed out.
	f32 coarsest = m_tiles.empty() ? 0.0f : m_tiles.front().blocks_per_pixel;
	u8 day = 255 * (NIGHT_SHARE + (1.0f - NIGHT_SHARE) * rangelim(m_daylight, 0.0f, 1.0f));
	for (const Tile &tile : m_tiles) {
		if (tile.blocks_per_pixel < coarsest && tile.blocks_per_pixel * m_zoom < 0.5f)
			continue;
		v2f a = toScreen(v2f(tile.corner.X, tile.corner.Y + tile.size));
		v2f b = toScreen(v2f(tile.corner.X + tile.size, tile.corner.Y));
		core::rect<f32> box(a.X, a.Y, b.X, b.Y);
		bool lit = tile.light && m_daylight < 1.0f;
		video::SColor colour = lit ? video::SColor(255, day, day, day) :
				video::SColor(255, 255, 255, 255);
		drawClipped(driver, tile.texture, box, clip, colour,
				video::EMT_TRANSPARENT_ALPHA_CHANNEL, 0.0f);
		// Lamp light gives back what the night took away. The light picture
		// is the tile's own colours, as solid as the lamp light is strong,
		// drawn over the darkened tile: colour x (day + light x (1 - day)).
		// (Luanti's 2D drawing only blends by alpha, so no adding.)
		if (lit)
			drawClipped(driver, tile.light, box, clip,
					video::SColor(255, 255, 255, 255),
					video::EMT_TRANSPARENT_ALPHA_CHANNEL, 0.0f);
	}

	// A pale square on the block under the pointer, when zoomed in.
	if (m_pointer_inside && !m_doing.menu_open && m_zoom >= POINTER_SQUARE_ZOOM) {
		v2s32 block = blockAt(m_pointer);
		v2f a = toScreen(v2f(block.X, block.Y + 1));
		v2f b = toScreen(v2f(block.X + 1, block.Y));
		driver->draw2DRectangle(video::SColor(70, 255, 255, 255),
				core::rect<s32>(a.X, a.Y, b.X, b.Y), &clip);
	}

	// The box being drawn with the right button.
	if (m_doing.boxing) {
		core::rect<s32> box(m_doing.press_at, m_pointer);
		box.repair();
		driver->draw2DRectangle(video::SColor(60, 255, 255, 255), box, &clip);
		drawOutline(driver, box, video::SColor(200, 255, 255, 255));
	}

	// The markers, the same size at every zoom, turned about their middle.
	for (const Marker &m : m_markers) {
		v2f at = toScreen(v2f(m.pos.X + 0.5f, m.pos.Y + 0.5f));
		if (!clip.isPointInside(v2s32(at.X, at.Y)))
			continue;
		f32 half = m.size / 2.0f;
		f32 angle = m.turn * core::DEGTORAD;
		f32 c = std::cos(angle), s = std::sin(angle);
		// Corners before turning, then turned anticlockwise on screen.
		v2f corners[4] = {{-half, -half}, {half, -half}, {half, half}, {-half, half}};
		f32 uv[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
		video::S3DVertex vertices[4];
		for (int i = 0; i < 4; i++) {
			f32 x = corners[i].X * c + corners[i].Y * s;
			f32 y = -corners[i].X * s + corners[i].Y * c;
			vertices[i] = video::S3DVertex(at.X + x, at.Y + y, 0, 0, 0, 0,
					video::SColor(255, 255, 255, 255), uv[i][0], uv[i][1]);
		}
		const u16 indices[6] = {0, 1, 2, 0, 2, 3};
		video::SMaterial material = driver->getMaterial2D();
		material.MaterialType = video::EMT_TRANSPARENT_ALPHA_CHANNEL;
		material.setTexture(0, m.texture);
		driver->setMaterial(material);
		driver->draw2DVertexPrimitiveList(vertices, 4, indices, 2);
	}

	// The coordinates of the block under the pointer, at the top middle.
	gui::IGUIFont *font = g_fontengine->getFont();

	// The tooltip of the marker under the pointer (the top one, drawn last),
	// just below and right of the pointer.
	if (font && m_pointer_inside && !m_doing.menu_open && !m_doing.left_down) {
		const Marker *under = nullptr;
		for (const Marker &m : m_markers) {
			v2f at = toScreen(v2f(m.pos.X + 0.5f, m.pos.Y + 0.5f));
			f32 half = std::max(m.size / 2.0f, 6.0f);
			if (!m.tooltip.empty() && std::fabs(at.X - m_pointer.X) <= half &&
					std::fabs(at.Y - m_pointer.Y) <= half)
				under = &m;
		}
		if (under) {
			core::dimension2d<u32> size = font->getDimension(under->tooltip.c_str());
			s32 x = m_pointer.X + 14, y = m_pointer.Y + 18;
			core::rect<s32> back(x - 4, y - 2, x + size.Width + 4, y + size.Height + 2);
			driver->draw2DRectangle(video::SColor(220, 20, 20, 24), back, &clip);
			font->draw(under->tooltip.c_str(), core::rect<s32>(x, y, x + size.Width, y + size.Height),
					video::SColor(255, 255, 255, 255), false, false, &clip);
		}
	}

	if (font && m_pointer_inside) {
		v2s32 block = blockAt(m_pointer);
		std::wstring text = utf8_to_wide("X: " + itos(block.X) + "  Z: " + itos(block.Y));
		core::dimension2d<u32> size = font->getDimension(text.c_str());
		s32 x = AbsoluteRect.getCenter().X - size.Width / 2;
		s32 y = AbsoluteRect.UpperLeftCorner.Y + 4;
		core::rect<s32> back(x - 4, y - 2, x + size.Width + 4, y + size.Height + 2);
		driver->draw2DRectangle(video::SColor(140, 0, 0, 0), back, &clip);
		font->draw(text.c_str(), core::rect<s32>(x, y, x + size.Width, y + size.Height),
				video::SColor(255, 255, 255, 255), false, false, &clip);
	}

	// The zoom at the bottom middle, as the wheel shows it ("7.47x").
	if (font) {
		char zoom_text[32];
		snprintf(zoom_text, sizeof(zoom_text), "%.2fx", m_zoom);
		std::wstring text = utf8_to_wide(zoom_text);
		core::dimension2d<u32> size = font->getDimension(text.c_str());
		s32 x = AbsoluteRect.getCenter().X - size.Width / 2;
		s32 y = AbsoluteRect.LowerRightCorner.Y - size.Height - 6;
		core::rect<s32> back(x - 4, y - 2, x + size.Width + 4, y + size.Height + 2);
		driver->draw2DRectangle(video::SColor(140, 0, 0, 0), back, &clip);
		font->draw(text.c_str(), core::rect<s32>(x, y, x + size.Width, y + size.Height),
				video::SColor(255, 255, 255, 255), false, false, &clip);
	}

	if (m_doing.menu_open)
		drawMenu();

	// Send the view once the wheel has been still a moment.
	if (m_doing.view_changed && !m_doing.left_down && m_zoom == m_doing.zoom_target &&
			now - m_doing.wheel_ms >= WHEEL_SETTLE_MS) {
		m_doing.view_changed = false;
		send("VIEW:" + ftos(m_centre.X) + "," + ftos(m_centre.Y) + "," + ftos(m_doing.zoom_target));
	}

	// Send the block the pointer rests on.
	if (m_pointer_inside && !m_doing.left_down && !m_doing.right_down && !m_doing.menu_open &&
			now - m_pointer_still_since >= HOVER_REST_MS) {
		v2s32 block = blockAt(m_pointer);
		if (block != m_hover_sent) {
			m_hover_sent = block;
			send("HOVER:" + itos(block.X) + "," + itos(block.Y));
		}
	}

	IGUIElement::draw();
}

// The menu's box: a title line with the place's coordinates, then a line
// for each item.
void GUIMap::drawMenu()
{
	video::IVideoDriver *driver = Environment->getVideoDriver();
	gui::IGUIFont *font = g_fontengine->getFont();
	if (!font)
		return;

	// The chosen block, marked.
	v2f a = toScreen(v2f(m_doing.menu_block.X, m_doing.menu_block.Y + 1));
	v2f b = toScreen(v2f(m_doing.menu_block.X + 1, m_doing.menu_block.Y));
	driver->draw2DRectangle(video::SColor(150, 255, 160, 160),
			core::rect<s32>(a.X, a.Y, b.X, b.Y), &AbsoluteClippingRect);

	std::wstring title = utf8_to_wide("X: " + itos(m_doing.menu_block.X) + "  Z: " + itos(m_doing.menu_block.Y));
	s32 line = font->getDimension(L"Xg").Height + 6;
	u32 width = font->getDimension(title.c_str()).Width;
	for (const std::wstring &item : m_menu_items)
		width = std::max(width, font->getDimension(item.c_str()).Width);
	width += 16;

	driver->draw2DRectangle(video::SColor(230, 20, 20, 24), m_doing.menu_rect);
	drawOutline(driver, m_doing.menu_rect, video::SColor(255, 255, 255, 255));

	s32 x = m_doing.menu_rect.UpperLeftCorner.X;
	s32 y = m_doing.menu_rect.UpperLeftCorner.Y;
	driver->draw2DRectangle(video::SColor(255, 90, 90, 96),
			core::rect<s32>(x, y, m_doing.menu_rect.LowerRightCorner.X, y + line));
	font->draw(title.c_str(), core::rect<s32>(x, y + 3, x + width, y + line),
			video::SColor(255, 255, 255, 255), true, false);
	s32 hovered = menuItemAt(m_pointer);
	for (size_t i = 0; i < m_menu_items.size(); i++) {
		s32 top = y + line * (i + 1);
		core::rect<s32> row(x, top, m_doing.menu_rect.LowerRightCorner.X, top + line);
		if ((s32)i == hovered)
			driver->draw2DRectangle(video::SColor(255, 60, 60, 70), row);
		font->draw(m_menu_items[i].c_str(), core::rect<s32>(x, top + 3, x + width, top + line),
				video::SColor(255, 255, 255, 255), true, false);
	}
}

s32 GUIMap::menuItemAt(v2s32 pos) const
{
	if (!m_doing.menu_open || !m_doing.menu_rect.isPointInside(pos))
		return -1;
	gui::IGUIFont *font = g_fontengine->getFont();
	s32 line = font->getDimension(L"Xg").Height + 6;
	s32 row = (pos.Y - m_doing.menu_rect.UpperLeftCorner.Y) / line - 1;
	if (row < 0 || row >= (s32)m_menu_items.size())
		return -1;
	return row;
}

bool GUIMap::OnEvent(const SEvent &event)
{
	if (event.EventType == EET_MOUSE_INPUT_EVENT) {
		const SEvent::SMouseInput &mouse = event.MouseInput;
		v2s32 pos(mouse.X, mouse.Y);
		if (pos != m_pointer)
			m_pointer_still_since = porting::getTimeMs();
		m_pointer = pos;
		m_pointer_inside = AbsoluteClippingRect.isPointInside(pos);

		switch (mouse.Event) {
		case EMIE_MOUSE_WHEEL: {
			if (m_doing.menu_open)
				return true;
			f32 step = mouse.Control ? WHEEL_STEP_FINE : WHEEL_STEP;
			zoomBy(mouse.Wheel > 0 ? step : 1.0f / step, v2f(pos.X, pos.Y));
			return true;
		}
		case EMIE_LMOUSE_PRESSED_DOWN:
			if (m_doing.menu_open) {
				s32 item = menuItemAt(pos);
				m_doing.menu_open = false;
				// Count the block under the pointer as already sent, so no
				// HOVER follows the menu's answer. "Go there" closes the
				// GUI screen, and a HOVER sent after that makes the server
				// warn about a GUI screen it hasn't sent.
				m_hover_sent = blockAt(pos);
				if (item >= 0)
					send("MENU:" + itos(item + 1) + "," + itos(m_doing.menu_block.X) + "," +
							itos(m_doing.menu_block.Y));
				return true;
			}
			Environment->setFocus(this);
			m_doing.left_down = true;
			m_doing.dragging = false;
			m_doing.press_at = pos;
			m_doing.press_centre = m_centre;
			// Stop any glide where it is, so the drag starts from what's seen.
			m_doing.zoom_target = m_zoom;
			return true;
		case EMIE_MOUSE_MOVED:
			if (m_doing.left_down) {
				v2s32 moved = pos - m_doing.press_at;
				if (!m_doing.dragging && (std::abs(moved.X) > DRAG_START || std::abs(moved.Y) > DRAG_START))
					m_doing.dragging = true;
				if (m_doing.dragging) {
					m_centre.X = m_doing.press_centre.X - moved.X / m_zoom;
					m_centre.Y = m_doing.press_centre.Y + moved.Y / m_zoom;
				}
				return true;
			}
			if (m_doing.right_down) {
				v2s32 moved = pos - m_doing.press_at;
				if (!m_doing.boxing && (std::abs(moved.X) > DRAG_START || std::abs(moved.Y) > DRAG_START))
					m_doing.boxing = true;
				return true;
			}
			return m_pointer_inside;
		case EMIE_LMOUSE_LEFT_UP:
			if (!m_doing.left_down)
				break;
			m_doing.left_down = false;
			if (m_doing.dragging) {
				m_doing.dragging = false;
				m_doing.view_changed = true;
				m_doing.wheel_ms = 0;
			} else {
				v2s32 block = blockAt(pos);
				send("CLICK:" + itos(block.X) + "," + itos(block.Y));
			}
			return true;
		case EMIE_RMOUSE_PRESSED_DOWN:
			m_doing.menu_open = false;
			Environment->setFocus(this);
			m_doing.right_down = true;
			m_doing.boxing = false;
			m_doing.press_at = pos;
			return true;
		case EMIE_RMOUSE_LEFT_UP: {
			if (!m_doing.right_down)
				break;
			m_doing.right_down = false;
			if (m_doing.boxing) {
				m_doing.boxing = false;
				v2s32 a = blockAt(m_doing.press_at), b = blockAt(pos);
				send("AREA:" + itos(std::min(a.X, b.X)) + "," + itos(std::min(a.Y, b.Y)) + "," +
						itos(std::max(a.X, b.X)) + "," + itos(std::max(a.Y, b.Y)));
				return true;
			}
			m_doing.menu_block = blockAt(pos);
			if (m_menu_items.empty()) {
				send("MENU:0," + itos(m_doing.menu_block.X) + "," + itos(m_doing.menu_block.Y));
				return true;
			}
			// Open the menu at the pointer, kept inside the map.
			gui::IGUIFont *font = g_fontengine->getFont();
			s32 line = font->getDimension(L"Xg").Height + 6;
			u32 width = font->getDimension(L"X: -00000  Z: -00000").Width;
			for (const std::wstring &item : m_menu_items)
				width = std::max(width, font->getDimension(item.c_str()).Width);
			width += 16;
			s32 height = line * (m_menu_items.size() + 1);
			s32 x = std::min<s32>(pos.X, AbsoluteRect.LowerRightCorner.X - width);
			s32 y = std::min<s32>(pos.Y, AbsoluteRect.LowerRightCorner.Y - height);
			x = std::max(x, AbsoluteRect.UpperLeftCorner.X);
			y = std::max(y, AbsoluteRect.UpperLeftCorner.Y);
			m_doing.menu_rect = core::rect<s32>(x, y, x + width, y + height);
			m_doing.menu_open = true;
			return true;
		}
		default:
			break;
		}
	} else if (event.EventType == EET_KEY_INPUT_EVENT && event.KeyInput.PressedDown) {
		// The arrow keys move the map an eighth of its width.
		f32 step = AbsoluteRect.getWidth() / 8.0f / m_zoom;
		v2f move;
		switch (event.KeyInput.Key) {
		case KEY_LEFT:  move.X = -step; break;
		case KEY_RIGHT: move.X = step; break;
		case KEY_UP:    move.Y = step; break;
		case KEY_DOWN:  move.Y = -step; break;
		default: break;
		}
		if (move.X != 0.0f || move.Y != 0.0f) {
			m_centre += move;
			m_doing.view_changed = true;
			m_doing.wheel_ms = 0;
			return true;
		}
	}

	return IGUIElement::OnEvent(event);
}
