// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2013 celeron55, Perttu Ahola <celeron55@gmail.com>

#include "test.h"

#include "gamedef.h"
#include "nodedef.h"
#include "content_mapnode.h"
#include "constants.h"

class TestMapNode : public TestBase
{
public:
	TestMapNode() { TestManager::registerTestModule(this); }
	const char *getName() { return "TestMapNode"; }

	void runTests(IGameDef *gamedef);

	void testNodeProperties(const NodeDefManager *nodedef);
	void testWallmountedLevel();
};

static TestMapNode g_test_instance;

void TestMapNode::runTests(IGameDef *gamedef)
{
	TEST(testNodeProperties, gamedef->getNodeDefManager());
	TEST(testWallmountedLevel);
}

////////////////////////////////////////////////////////////////////////////////

void TestMapNode::testNodeProperties(const NodeDefManager *nodedef)
{
	MapNode n(CONTENT_AIR);

	ContentLightingFlags f = nodedef->getLightingFlags(n);
	UASSERT(n.getContent() == CONTENT_AIR);
	UASSERT(n.getLight(LIGHTBANK_DAY, f) == 0);
	UASSERT(n.getLight(LIGHTBANK_NIGHT, f) == 0);

	// Transparency
	n.setContent(CONTENT_AIR);
	UASSERT(nodedef->get(n).light_propagates == true);
}

// ShedCraft: a leveled box stuck to a face gets thicker from param2.
void TestMapNode::testWallmountedLevel()
{
	NodeDefManager *ndef = createNodeDefManager();
	ContentFeatures f;
	f.name = "test:stacking_panel";
	f.drawtype = NDT_NODEBOX;
	f.param_type_2 = CPT2_WALLMOUNTED;
	f.node_box.type = NODEBOX_LEVELED;
	f.node_box.fixed.emplace_back(-BS / 2, -BS / 2, -BS / 2, BS / 2, 0, BS / 2);
	f.leveled = 8;
	f.leveled_max = 64;
	content_t c = ndef->set("test:stacking_panel", std::move(f));

	// On the floor (1), 0 in the spare bits: as thick as its definition says.
	UASSERTEQ(int, MapNode(c, 0, 1).getLevel(ndef), 8);
	// Five sixteenths, and no thicker than a whole node.
	UASSERTEQ(int, MapNode(c, 0, 1 + 5 * 8).getLevel(ndef), 20);
	UASSERTEQ(int, MapNode(c, 0, 1 + 31 * 8).getLevel(ndef), 64);

	// It grows away from the face it's on, whichever that is.
	std::vector<aabb3f> boxes;
	MapNode(c, 0, 1 + 4 * 8).getCollisionBoxes(ndef, &boxes, 0);
	UASSERTEQ(size_t, boxes.size(), 1);
	UASSERT(fabsf(boxes[0].MinEdge.Y + BS / 2) < 0.001f);
	UASSERT(fabsf(boxes[0].MaxEdge.Y + BS / 4) < 0.001f);
	boxes.clear();
	MapNode(c, 0, 2 + 4 * 8).getCollisionBoxes(ndef, &boxes, 0); // stuck to +X
	UASSERTEQ(size_t, boxes.size(), 1);
	UASSERT(fabsf(boxes[0].MinEdge.X - BS / 4) < 0.001f);
	UASSERT(fabsf(boxes[0].MaxEdge.X - BS / 2) < 0.001f);

	delete ndef;
}
