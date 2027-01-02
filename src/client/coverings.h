// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later

/*
	ShedCraft (job 484): coverings.

	A covering is a picture drawn on one face of a node, read from the
	node's metadata. It takes no space and is not a node, so wallpaper,
	flooring, marks and graffiti need no node types of their own. The engine
	only draws them: every rule about which covering goes where is the game's.

	The metadata key "coverings" holds one covering a line, in stacking order
	(the first line is nearest the face):

		<face> <picture> [option=value ...]

	See "Coverings" in doc/lua_api.md for the faces, the options and examples.
	Used by mesh_generator_thread.cpp (reading, on the main thread) and
	content_mapblock.cpp (drawing, on the mesh threads).
*/

#pragma once

#include "irrlichttypes.h"
#include "irr_v3d.h"
#include <SColor.h>
#include "irr_aabb3d.h"
#include <memory>
#include <string>
#include <vector>

// The node metadata key that holds the covering lines.
extern const char *const COVERINGS_META_KEY;

// Lines past this many on one face are not drawn.
constexpr int COVERINGS_MAX_PER_FACE = 4;

// How far each line past the first stands off the one under it, as a share of
// picture_gap. Small, so marks over marks look flat, not built up. A quarter
// drew the same as a whole gap 60 and 100 blocks away, straight on and at 45
// degrees; a tenth flickered.
constexpr f32 COVERINGS_STACK_STEP = 0.25f;

// One covering line as written in the metadata.
struct CoveringLine
{
	// The face, in content_mapblock.cpp's tile_dirs order:
	// 0 up, 1 down, 2 east (+X), 3 west (-X), 4 north (+Z), 5 south (-Z).
	u8 face = 0;
	// The picture: a texture name, modifiers allowed. Empty means the face's
	// own picture (written "-").
	std::string picture;
	// paint=: multiplied with the picture, so its detail shows through.
	video::SColor paint = video::SColor(0xFFFFFFFF);
	// tile= and world=: the picture covers tiles_w by tiles_h nodes, and this
	// line shows one tile of it. With world=, the tile comes from the node's
	// position, so the pattern runs on across nodes.
	u16 tiles_w = 1;
	u16 tiles_h = 1;
	u16 tile_x = 0; // from 0, counted from the left
	u16 tile_y = 0; // from 0, counted from the top
	bool world = false;
	// part=: the part of the face covered, in sixteenths of a node,
	// x1, y1, x2, y2 from the bottom left as the face is seen from outside.
	u8 part[4] = {0, 0, 16, 16};
};

/*
	Read the text of a node's "coverings" metadata. Lines that can't be read
	are skipped: `skipped` (if given) counts them and `first_error` (if given)
	describes the first one, for the log.
*/
std::vector<CoveringLine> parse_coverings(const std::string &text,
		int *skipped = nullptr, std::string *first_error = nullptr);

// One covering, ready to draw: its line, where it is, and its picture.
struct CoveringFace
{
	v3s16 pos; // absolute node position
	CoveringLine line;
	u8 layer = 0; // its place in the stack on this face, 0 nearest the face
	// Looked up on the main thread. The mesh thread gets the texture from
	// its id, because Luanti can swap a texture when its picture arrives
	// later. 0 when the line uses the face's own picture.
	u32 texture_id = 0;
	u32 shader_id = 0;
	// The picture has no see-through pixels, so if the line covers the whole
	// face, nothing under it (the face, lines nearer it) needs drawing.
	bool picture_opaque = false;
};

// The coverings of one map block. Made on the main thread and never changed
// afterwards, so mesh threads can share it without locking.
using CoveringList = std::vector<CoveringFace>;
using CoveringListPtr = std::shared_ptr<const CoveringList>;

// One flat piece of a covering, as seen from in front of its face: from s0 to
// s1 across and t0 to t1 up (0 to 1, from the bottom left), and how far out
// from the middle of the node it is (0.5 is the node's edge).
struct CoveringPiece
{
	f32 s0, t0, s1, t1;
	f32 depth;
};

/*
	The pieces of a covering on a nodebox (a slab, stairs, a panel): one for
	each of its boxes (in BS units, already turned) whose face looks along
	`dir`, cut to fit the box and to `part`. Left out are faces wholly inside
	another of the boxes, and, when `edge_hidden`, those at the node's edge (an
	opaque node is next to them). `right` and `up` are the picture's own.
*/
std::vector<CoveringPiece> covering_pieces(const std::vector<aabb3f> &boxes,
		v3s16 dir, v3s16 right, v3s16 up, const CoveringPiece &part, bool edge_hidden);

// A key for one face of one node: its position and face (0 to 5).
inline u64 covering_face_key(v3s16 pos, u8 face)
{
	return ((u64)(u16)pos.X << 35) | ((u64)(u16)pos.Y << 19) |
		((u64)(u16)pos.Z << 3) | face;
}
