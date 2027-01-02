// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later

// ShedCraft (job 484): reading covering lines (src/client/coverings.cpp).

#include "test.h"

#include <cmath>

#include "client/coverings.h"
#include "constants.h"

class TestCoverings : public TestBase
{
public:
	TestCoverings() { TestManager::registerTestModule(this); }
	const char *getName() { return "TestCoverings"; }

	void runTests(IGameDef *gamedef);

	void testPlainLines();
	void testOptions();
	void testBadLines();
	void testPieces();
};

static TestCoverings g_test_instance;

void TestCoverings::runTests(IGameDef *gamedef)
{
	TEST(testPlainLines);
	TEST(testOptions);
	TEST(testBadLines);
	TEST(testPieces);
}

void TestCoverings::testPlainLines()
{
	int skipped = -1;
	auto lines = parse_coverings(
			"north paper.png\n"
			"  up   carpet.png^[colorize:#00f  \n"
			"\n"
			"south -\n", &skipped);
	UASSERTEQ(int, skipped, 0);
	UASSERTEQ(size_t, lines.size(), 3);

	UASSERTEQ(int, lines[0].face, 4);
	UASSERT(lines[0].picture == "paper.png");
	UASSERTEQ(u32, lines[0].paint.color, 0xFFFFFFFF);
	UASSERTEQ(int, lines[0].tiles_w, 1);
	UASSERTEQ(int, lines[0].part[2], 16);
	UASSERT(!lines[0].world);

	UASSERTEQ(int, lines[1].face, 0);
	UASSERT(lines[1].picture == "carpet.png^[colorize:#00f");

	// "-" is the face's own picture.
	UASSERTEQ(int, lines[2].face, 5);
	UASSERT(lines[2].picture.empty());

	UASSERTEQ(size_t, parse_coverings("").size(), 0);
}

void TestCoverings::testOptions()
{
	int skipped = -1;
	auto lines = parse_coverings(
			"east - paint=#ff8000\n"
			"west piece.png tile=6x3:5,2\n"
			"down floral.png world=2x4 part=0,0,8,16\n", &skipped);
	UASSERTEQ(int, skipped, 0);
	UASSERTEQ(size_t, lines.size(), 3);

	UASSERTEQ(int, lines[0].face, 2);
	UASSERTEQ(u32, lines[0].paint.color, 0xFFFF8000);

	UASSERTEQ(int, lines[1].face, 3);
	UASSERTEQ(int, lines[1].tiles_w, 6);
	UASSERTEQ(int, lines[1].tiles_h, 3);
	UASSERTEQ(int, lines[1].tile_x, 5);
	UASSERTEQ(int, lines[1].tile_y, 2);
	UASSERT(!lines[1].world);

	UASSERTEQ(int, lines[2].face, 1);
	UASSERT(lines[2].world);
	UASSERTEQ(int, lines[2].tiles_w, 2);
	UASSERTEQ(int, lines[2].tiles_h, 4);
	UASSERTEQ(int, lines[2].part[0], 0);
	UASSERTEQ(int, lines[2].part[1], 0);
	UASSERTEQ(int, lines[2].part[2], 8);
	UASSERTEQ(int, lines[2].part[3], 16);
}

void TestCoverings::testBadLines()
{
	int skipped = -1;
	std::string error;
	auto lines = parse_coverings(
			"sideways paper.png\n"     // not a face
			"north\n"                  // no picture
			"north a.png paint=#zz\n"  // not a colour
			"north a.png tile=2x2:2,0\n" // tile outside the picture
			"north a.png world=0x3\n"  // no size
			"north a.png part=8,0,8,16\n" // no area
			"north a.png part=0,0,17,16\n" // past the edge
			"north a.png shine=yes\n"  // unknown option
			"north a.png bare\n"       // no =
			"north good.png\n", &skipped, &error);
	UASSERTEQ(int, skipped, 9);
	UASSERTEQ(size_t, lines.size(), 1);
	UASSERT(lines[0].picture == "good.png");
	UASSERT(error.find("sideways") != std::string::npos);
}

void TestCoverings::testPieces()
{
	const CoveringPiece whole{0, 0, 1, 1, 0.5f};
	const v3s16 x(1, 0, 0), y(0, 1, 0), z(0, 0, 1);
	// Stairs: a slab with half a slab on top at the back (+Z).
	std::vector<aabb3f> stairs = {
		aabb3f(-0.5f * BS, -0.5f * BS, -0.5f * BS, 0.5f * BS, 0, 0.5f * BS),
		aabb3f(-0.5f * BS, 0, 0, 0.5f * BS, 0.5f * BS, 0.5f * BS),
	};

	// Up: both treads, the low one half way down the node.
	auto up = covering_pieces(stairs, y, x, z, whole, false);
	UASSERTEQ(size_t, up.size(), 2);
	UASSERT(std::fabs(up[0].depth) < 0.01f);
	UASSERT(std::fabs(up[1].depth - 0.5f) < 0.01f);
	UASSERT(std::fabs(up[1].t0 - 0.5f) < 0.01f && std::fabs(up[1].t1 - 1) < 0.01f);
	// With a block above, only the low one shows.
	up = covering_pieces(stairs, y, x, z, whole, true);
	UASSERTEQ(size_t, up.size(), 1);
	UASSERT(std::fabs(up[0].depth) < 0.01f);

	// Down: the bottom. The underside of the top step is inside the slab.
	auto down = covering_pieces(stairs, -y, x, -z, whole, false);
	UASSERTEQ(size_t, down.size(), 1);
	UASSERT(std::fabs(down[0].depth - 0.5f) < 0.01f);

	// The front (-Z): the two risers, the upper one set back.
	auto front = covering_pieces(stairs, -z, x, y, whole, false);
	UASSERTEQ(size_t, front.size(), 2);
	UASSERT(std::fabs(front[0].t1 - 0.5f) < 0.01f);
	UASSERT(std::fabs(front[1].t0 - 0.5f) < 0.01f);
	UASSERT(std::fabs(front[1].depth) < 0.01f);

	// part= cuts them: the left half, of both.
	auto half = covering_pieces(stairs, -z, x, y, CoveringPiece{0, 0, 0.5f, 1, 0.5f}, false);
	UASSERTEQ(size_t, half.size(), 2);
	UASSERT(std::fabs(half[0].s1 - 0.5f) < 0.01f);
}
