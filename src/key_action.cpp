// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later

// ShedCraft: see work_out_held_key_actions in key_action.h

#include "key_action.h"
#include "util/string.h"
#include <algorithm>

HeldKeyActions work_out_held_key_actions(
		const std::vector<std::pair<std::string, std::string>> &bindings,
		const std::set<std::string> &held)
{
	// Every combo whose keys are all held, with its action
	std::vector<std::pair<const std::string *, std::set<std::string>>> down;
	for (const auto &binding : bindings) {
		for (const auto &combo : str_split(binding.second, '|')) {
			std::set<std::string> keys;
			for (const auto &key : str_split(combo, '+')) {
				if (!key.empty())
					keys.insert(key);
			}
			if (keys.empty())
				continue;
			bool all_held = std::includes(held.begin(), held.end(),
					keys.begin(), keys.end());
			if (all_held)
				down.emplace_back(&binding.first, std::move(keys));
		}
	}

	HeldKeyActions result;
	for (const auto &[action, keys] : down) {
		// Rule 2: not when a bigger held combo holds all of this one's keys
		bool beaten = false;
		for (const auto &other : down) {
			if (other.second.size() > keys.size() &&
					std::includes(other.second.begin(), other.second.end(),
						keys.begin(), keys.end())) {
				beaten = true;
				break;
			}
		}
		if (beaten)
			continue;
		result.actions.insert(*action);
		// Rule 3: a combo of two or more keys takes its keys
		if (keys.size() >= 2)
			result.taken_keys.insert(keys.begin(), keys.end());
	}
	return result;
}
