/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "settings/settings_type.h"

namespace Settings::Builder {
class SectionBuilder;
} // namespace Settings::Builder

namespace Main {
class Session;
} // namespace Main

namespace Ui {
class GenericBox;
} // namespace Ui

namespace MyGram {

[[nodiscard]] Settings::Type SectionId();

void BuildSection(not_null<Settings::Builder::SectionBuilder*> builder);

void ShowArchiveBox(
	not_null<Ui::GenericBox*> box,
	not_null<Main::Session*> session);

} // namespace MyGram
