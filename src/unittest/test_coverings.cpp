// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later

// ShedCraft (job 484): reading covering lines (src/client/coverings.cpp).

#include "test.h"

#include "client/coverings.h"

class TestCoverings : public TestBase
{
public:
	TestCoverings() { TestManager::registerTestModule(this); }
	const char *getName() { return "TestCoverings"; }

	void runTests(IGameDef *gamedef);

	void testPlainLines();
	void testOptions();
	void testBadLines();
};

static TestCoverings g_test_instance;

void TestCoverings::runTests(IGameDef *gamedef)
{
	TEST(testPlainLines);
	TEST(testOptions);
	TEST(testBadLines);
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
