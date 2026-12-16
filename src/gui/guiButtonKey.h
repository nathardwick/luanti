// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later

#pragma once

#include "guiButton.h"
#include "client/keycode.h"
#include "util/string.h"
#include "gettext.h"


class GUIButtonKey : public GUIButton
{
	using super = GUIButton;

public:
	//! Constructor
	GUIButtonKey(gui::IGUIEnvironment *environment, gui::IGUIElement *parent,
			s32 id, core::rect<s32> rectangle, ISimpleTextureSource *tsrc,
			bool noclip = false)
		: GUIButton(environment, parent, id, rectangle, tsrc, noclip) {}

	//! Sets the text for the key field
	// ShedCraft: the text may be a combo, keys joined with "+".
	virtual void setText(const wchar_t *text) override;

	//! Gets the value for the key field
	virtual const wchar_t *getText() const override
	{
		return keysym.c_str();
	}

	//! Do not drop returned handle
	static GUIButtonKey *addButton(gui::IGUIEnvironment *environment,
			const core::rect<s32> &rectangle, ISimpleTextureSource *tsrc,
			IGUIElement *parent, s32 id, const wchar_t *text = L"",
			const wchar_t *tooltiptext = L"");

	//! Called if an event happened
	virtual bool OnEvent(const SEvent &event) override;

private:
	void sendKey();

	//! Start key capture
	void startCapture()
	{
		if (nostart) {
			nostart = false;
			return;
		}
		capturing = true;
		captured.clear();
		super::setText(wstrgettext("Press Button").c_str());
	}

	//! Cancel key capture
	// inhibit_restart: whether the next call to startCapture should be inhibited
	void cancelCapture(bool inhibit_restart = false)
	{
		capturing = false;
		nostart |= inhibit_restart;
		super::setText(utf8_to_wide(keysName()).c_str());
	}

	//! Sets the key or keys
	void setKeys(const std::vector<KeyPress> &keys);

	//! ShedCraft: adds a key held down while capturing, so holding Ctrl
	// then pressing Z records the combo Ctrl+Z
	void addCapturedKey(KeyPress key);

	//! The keys' names, joined with "+"
	std::string keysName() const;

	bool capturing = false;
	bool nostart = false;
	// ShedCraft: a combo is more than one key, all held together
	std::vector<KeyPress> keys_value;
	std::vector<KeyPress> captured;
	std::wstring keysym;
};
