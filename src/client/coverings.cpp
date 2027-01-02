// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later

// ShedCraft (job 484): reading covering lines. See coverings.h.

#include "client/coverings.h"
#include "constants.h"
#include "util/string.h"
#include <algorithm>
#include <sstream>

const char *const COVERINGS_META_KEY = "coverings";

// The biggest picture a tile= or world= line can spread over, in nodes.
static constexpr int COVERINGS_MAX_TILES = 256;

// Face name to its index in tile_dirs, or -1.
static int face_index(const std::string &name)
{
	if (name == "up")    return 0;
	if (name == "down")  return 1;
	if (name == "east")  return 2;
	if (name == "west")  return 3;
	if (name == "north") return 4;
	if (name == "south") return 5;
	return -1;
}

// Read a whole number from `s`, or return false.
static bool read_int(const std::string &s, int min, int max, int &out)
{
	if (s.empty() || s.size() > 6)
		return false;
	for (char c : s)
		if (c < '0' || c > '9')
			return false;
	out = mystoi(s);
	return out >= min && out <= max;
}

// "WxH" into w and h, each 1 to COVERINGS_MAX_TILES.
static bool read_size(const std::string &s, int &w, int &h)
{
	size_t x = s.find('x');
	return x != std::string::npos &&
		read_int(s.substr(0, x), 1, COVERINGS_MAX_TILES, w) &&
		read_int(s.substr(x + 1), 1, COVERINGS_MAX_TILES, h);
}

// Read one option into `line`, or return a reason it can't be read.
static std::string read_option(const std::string &option, CoveringLine &line)
{
	size_t eq = option.find('=');
	if (eq == std::string::npos)
		return "\"" + option + "\" has no =";
	const std::string name = option.substr(0, eq);
	const std::string value = option.substr(eq + 1);

	if (name == "paint") {
		if (!parseColorString(value, line.paint, true))
			return "paint=" + value + " is not a colour";
		return "";
	}
	if (name == "tile") {
		// tile=WxH:X,Y
		size_t colon = value.find(':');
		size_t comma = value.find(',');
		int w, h, x, y;
		if (colon == std::string::npos || comma == std::string::npos || comma < colon ||
				!read_size(value.substr(0, colon), w, h) ||
				!read_int(value.substr(colon + 1, comma - colon - 1), 0, w - 1, x) ||
				!read_int(value.substr(comma + 1), 0, h - 1, y))
			return "tile=" + value + " is not WxH:X,Y inside the picture";
		line.tiles_w = w;
		line.tiles_h = h;
		line.tile_x = x;
		line.tile_y = y;
		line.world = false;
		return "";
	}
	if (name == "world") {
		// world=WxH
		int w, h;
		if (!read_size(value, w, h))
			return "world=" + value + " is not WxH";
		line.tiles_w = w;
		line.tiles_h = h;
		line.world = true;
		return "";
	}
	if (name == "part") {
		// part=x1,y1,x2,y2 in sixteenths
		std::vector<std::string> v = str_split(value, ',');
		int p[4];
		if (v.size() != 4)
			return "part=" + value + " needs four numbers";
		for (int i = 0; i < 4; i++)
			if (!read_int(v[i], 0, 16, p[i]))
				return "part=" + value + " needs numbers from 0 to 16";
		if (p[2] <= p[0] || p[3] <= p[1])
			return "part=" + value + " has no area";
		for (int i = 0; i < 4; i++)
			line.part[i] = p[i];
		return "";
	}
	return "unknown option " + name;
}

std::vector<CoveringLine> parse_coverings(const std::string &text,
		int *skipped, std::string *first_error)
{
	std::vector<CoveringLine> lines;
	int bad = 0;
	std::istringstream is(text);
	std::string raw;
	while (std::getline(is, raw)) {
		const std::string row(trim(raw));
		if (row.empty())
			continue;

		// Words are split by spaces; extra spaces between them are fine.
		std::vector<std::string> words;
		for (const std::string &w : str_split(row, ' '))
			if (!w.empty())
				words.push_back(w);

		CoveringLine line;
		std::string error;
		int face = face_index(words[0]);
		if (face < 0)
			error = "\"" + words[0] + "\" is not a face";
		else if (words.size() < 2)
			error = "no picture";
		else {
			line.face = face;
			if (words[1] != "-")
				line.picture = words[1];
			for (size_t i = 2; i < words.size() && error.empty(); i++)
				error = read_option(words[i], line);
		}

		if (error.empty()) {
			lines.push_back(line);
		} else {
			if (bad == 0 && first_error)
				*first_error = "\"" + row + "\": " + error;
			bad++;
		}
	}
	if (skipped)
		*skipped = bad;
	return lines;
}

// How far a box reaches along one of the six ways, in nodes from the middle:
// from `from` to `to`, `to` being the far side that way.
static void box_along(const aabb3f &box, v3s16 way, f32 &from, f32 &to)
{
	const v3f w(way.X, way.Y, way.Z);
	const f32 a = box.MinEdge.dotProduct(w) / BS, b = box.MaxEdge.dotProduct(w) / BS;
	from = std::min(a, b);
	to = std::max(a, b);
}

std::vector<CoveringPiece> covering_pieces(const std::vector<aabb3f> &boxes,
		v3s16 dir, v3s16 right, v3s16 up, const CoveringPiece &part, bool edge_hidden)
{
	constexpr f32 tiny = 0.001f;
	// Each box seen from in front of the face.
	struct Seen { f32 s0, s1, t0, t1, back, front; };
	std::vector<Seen> seen;
	for (const aabb3f &box : boxes) {
		Seen b;
		box_along(box, right, b.s0, b.s1);
		box_along(box, up, b.t0, b.t1);
		box_along(box, dir, b.back, b.front);
		b.s0 += 0.5f; b.s1 += 0.5f; b.t0 += 0.5f; b.t1 += 0.5f;
		seen.push_back(b);
	}

	std::vector<CoveringPiece> pieces;
	for (const Seen &b : seen) {
		if (edge_hidden && b.front > 0.5f - tiny)
			continue;
		const CoveringPiece piece{std::max(b.s0, part.s0), std::max(b.t0, part.t0),
				std::min(b.s1, part.s1), std::min(b.t1, part.t1), b.front};
		if (piece.s1 - piece.s0 < tiny || piece.t1 - piece.t0 < tiny)
			continue;
		// Wholly inside another box, or behind it: never seen.
		bool inside = false;
		for (const Seen &o : seen) {
			inside = inside || (o.back < b.front + tiny && o.front > b.front + tiny &&
					o.s0 < piece.s0 + tiny && o.s1 > piece.s1 - tiny &&
					o.t0 < piece.t0 + tiny && o.t1 > piece.t1 - tiny);
		}
		if (!inside)
			pieces.push_back(piece);
	}
	return pieces;
}
