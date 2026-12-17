// Luanti
// SPDX-License-Identifier: LGPL-2.1-or-later

#include "guiButtonKey.h"
#include <algorithm>
using namespace gui;

GUIButtonKey *GUIButtonKey::addButton(IGUIEnvironment *environment,
		const core::rect<s32> &rectangle, ISimpleTextureSource *tsrc,
		IGUIElement *parent, s32 id, const wchar_t *text,
		const wchar_t *tooltiptext)
{
	auto button = make_irr<GUIButtonKey>(environment,
			parent ? parent : environment->getRootGUIElement(), id, rectangle, tsrc);

	if (text)
		button->setText(text);

	if (tooltiptext)
		button->setToolTipText(tooltiptext);

	return button.get();
}

void GUIButtonKey::setText(const wchar_t *text)
{
	// ShedCraft: a combo's keys are joined with "+"
	std::vector<KeyPress> keys;
	for (const auto &part : str_split(wide_to_utf8(text), '+')) {
		KeyPress kp(part);
		if (kp)
			keys.push_back(kp);
	}
	setKeys(keys);
}

void GUIButtonKey::setKeys(const std::vector<KeyPress> &keys)
{
	keys_value = keys;
	std::string syms;
	for (const auto &kp : keys) {
		if (!syms.empty())
			syms += "+";
		syms += kp.sym();
	}
	keysym = utf8_to_wide(syms);
	super::setText(utf8_to_wide(keysName()).c_str());
}

void GUIButtonKey::addCapturedKey(KeyPress kp)
{
	if (std::find(captured.begin(), captured.end(), kp) != captured.end())
		return; // held down already (a key repeating)
	captured.push_back(kp);
	setKeys(captured);
}

std::string GUIButtonKey::keysName() const
{
	std::string name;
	for (const auto &kp : keys_value) {
		if (!name.empty())
			name += "+";
		name += kp.name();
	}
	return name;
}

void GUIButtonKey::sendKey()
{
	if (Parent) {
		SEvent e;
		e.EventType = EET_GUI_EVENT;
		e.GUIEvent.Caller = this;
		e.GUIEvent.Element = nullptr;
		e.GUIEvent.EventType = EGET_BUTTON_CLICKED;
		Parent->OnEvent(e);
	}
}

bool GUIButtonKey::OnEvent(const SEvent & event)
{
	switch(event.EventType)
	{
	case EET_KEY_INPUT_EVENT:
		if (!event.KeyInput.PressedDown) {
			bool wasPressed = isPressed();
			setPressed(false);
			if (capturing) {
				cancelCapture();
				if (event.KeyInput.Key != KEY_ESCAPE)
					sendKey();
				return true;
			} else if (wasPressed && (event.KeyInput.Key == KEY_RETURN || event.KeyInput.Key == KEY_SPACE)) {
				startCapture();
				return true;
			}
			break;
		} else if (capturing) {
			if (event.KeyInput.Key != KEY_ESCAPE) {
				setPressed(true);
				addCapturedKey(KeyPress(event.KeyInput));
			}
			return true;
		} else if (event.KeyInput.Key == KEY_RETURN || event.KeyInput.Key == KEY_SPACE) {
			setPressed(true);
			return true;
		}
		break;
	case EET_MOUSE_INPUT_EVENT: {
		auto in_rect = AbsoluteClippingRect.isPointInside(
				core::position2d<s32>(event.MouseInput.X, event.MouseInput.Y));
		switch (event.MouseInput.Event)
		{
		case EMIE_LMOUSE_LEFT_UP:
			if (!capturing && in_rect) {
				setPressed(false);
				startCapture();
				return true;
			}
			[[fallthrough]];
		case EMIE_MMOUSE_LEFT_UP:
		case EMIE_RMOUSE_LEFT_UP:
		case EMIE_XMOUSE_LEFT_UP:
			setPressed(false);
			if (capturing) {
				cancelCapture();
				sendKey();
				return true;
			}
			break;
		case EMIE_LMOUSE_PRESSED_DOWN:
			if (capturing) {
				if (event.MouseInput.Simulated) {
					cancelCapture(true);
					if (in_rect)
						return true;
				} else {
					setPressed(true);
					addCapturedKey(KeyPress(event.MouseInput));
					return true;
				}
			} else if (in_rect) {
				Environment->setFocus(this);
				setPressed(true);
				return true;
			}
			break;
		case EMIE_MMOUSE_PRESSED_DOWN:
		case EMIE_RMOUSE_PRESSED_DOWN:
		case EMIE_XMOUSE_PRESSED_DOWN:
			if (capturing) {
				setPressed(true);
				addCapturedKey(KeyPress(event.MouseInput));
				return true;
			}
			break;
		case EMIE_MOUSE_WHEEL:
			// ShedCraft: a notch of the wheel ends the combo, with any keys
			// held (Alt+Wheel Up), because the wheel is never held down.
			if (capturing && event.MouseInput.Wheel != 0.0f) {
				addCapturedKey(KeyPress::mouseWheel(event.MouseInput.Wheel > 0));
				setPressed(false);
				cancelCapture();
				sendKey();
				return true;
			}
			break;
		default:
			break;
		}
		break;
	}
	case EET_GUI_EVENT:
		if (event.GUIEvent.EventType == EGET_ELEMENT_FOCUS_LOST) {
			if (capturing)
				return true;
			else
				nostart = false; // lift nostart restriction if "mouse" (finger) is released outside the button
		}
		break;
	default:
		if (KeyPressEvent kpevent(event); kpevent) {
			if (kpevent.isPressed()) {
				if (capturing) {
					setPressed(true);
					addCapturedKey(kpevent.key);
					return true;
				}
			} else {
				if (isPressed() && std::find(keys_value.begin(), keys_value.end(), kpevent.key) != keys_value.end()) {
					setPressed(false);
					cancelCapture();
					sendKey();
					return true;
				}
			}
		}
		break;
	}

	return Parent ? Parent->OnEvent(event) : false;
}
