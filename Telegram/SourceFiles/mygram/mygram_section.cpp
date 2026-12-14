/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "mygram/mygram_section.h"

#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "mygram/mygram_archive.h"
#include "mygram/mygram_settings.h"
#include "settings/sections/settings_main.h"
#include "settings/settings_builder.h"
#include "settings/settings_common.h"
#include "settings/settings_common_session.h"
#include "ui/layers/box_content.h"
#include "ui/layers/generic_box.h"
#include "ui/rp_widget.h"
#include "ui/vertical_list.h"
#include "ui/widgets/checkbox.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/widgets/labels.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"

#include "styles/style_boxes.h"
#include "styles/style_layers.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"
#include "styles/style_widgets.h"

namespace MyGram {

void BuildSection(not_null<Settings::Builder::SectionBuilder*> builder);

namespace {

constexpr auto kMaxPreviewChars = 400;

[[nodiscard]] QString FormatEntry(const ArchivedMessage &entry) {
	const auto name = QString::fromUtf8(entry.peerName);
	return u"%1 - %2 (%3)\n%4"_q
		.arg(name.isEmpty() ? u"Unknown"_q : name)
		.arg(entry.date.toString(u"dd.MM.yyyy HH:mm"_q))
		.arg(entry.edited ? u"edited"_q : u"deleted"_q)
		.arg(QString::fromUtf8(entry.text).left(kMaxPreviewChars));
}

void AddToggle(
		not_null<Settings::Builder::SectionBuilder*> builder,
		QString id,
		const QString &title,
		QStringList keywords,
		bool checked,
		Fn<void(bool)> save) {
	const auto checkbox = builder->addCheckbox({
		.id = std::move(id),
		.title = rpl::single(title),
		.checked = checked,
		.keywords = std::move(keywords),
	});
	if (checkbox) {
		checkbox->checkedChanges(
		) | rpl::on_next(std::move(save), checkbox->lifetime());
	}
}

void BuildGhostSection(not_null<Settings::Builder::SectionBuilder*> builder) {
	builder->addSubsectionTitle({
		.id = u"mygram/ghost"_q,
		.title = rpl::single(u"Ghost mode"_q),
		.keywords = { u"ghost"_q, u"privacy"_q },
	});

	AddToggle(
		builder,
		u"mygram/ghost/read"_q,
		u"Send read receipts"_q,
		{ u"read"_q, u"receipts"_q },
		SendReadMessages(),
		[](bool value) { SetSendReadMessages(value); });

	AddToggle(
		builder,
		u"mygram/ghost/online"_q,
		u"Show me as online"_q,
		{ u"online"_q, u"status"_q },
		SendOnlineStatus(),
		[](bool value) { SetSendOnlineStatus(value); });

	AddToggle(
		builder,
		u"mygram/ghost/typing"_q,
		u"Send typing and upload progress"_q,
		{ u"typing"_q, u"upload"_q },
		SendTyping(),
		[](bool value) { SetSendTyping(value); });

	builder->addDividerText(rpl::single(
		u"With everything turned off the server never learns that you "
		"opened a chat, and other users always see you offline."_q));
}

void BuildArchiveSection(
		not_null<Settings::Builder::SectionBuilder*> builder,
		not_null<Main::Session*> session) {
	builder->addSubsectionTitle({
		.id = u"mygram/archive"_q,
		.title = rpl::single(u"Local archive"_q),
		.keywords = { u"archive"_q, u"deleted"_q, u"antirecall"_q },
	});

	AddToggle(
		builder,
		u"mygram/archive/deleted"_q,
		u"Keep deleted messages"_q,
		{ u"delete"_q, u"recall"_q, u"antirecall"_q },
		KeepDeletedMessages(),
		[](bool value) { SetKeepDeletedMessages(value); });

	AddToggle(
		builder,
		u"mygram/archive/edited"_q,
		u"Keep original texts of edited messages"_q,
		{ u"edit"_q, u"original"_q },
		KeepEditedMessages(),
		[](bool value) { SetKeepEditedMessages(value); });

	builder->addButton({
		.id = u"mygram/archive/open"_q,
		.title = rpl::single(u"Open archive"_q),
		.icon = { &st::menuIconArchive },
		.onClick = [=] {
			if (const auto show = session->tryResolveWindow()) {
				show->show(Box(ShowArchiveBox, session));
			}
		},
		.keywords = { u"archive"_q, u"history"_q },
	});
}

void BuildFilterSection(not_null<Settings::Builder::SectionBuilder*> builder) {
	builder->addSubsectionTitle({
		.id = u"mygram/filter"_q,
		.title = rpl::single(u"Notification filter"_q),
		.keywords = { u"filter"_q, u"words"_q, u"mute"_q },
	});

	builder->add(
		[](const Settings::Builder::WidgetContext &ctx) {
			auto field = object_ptr<Ui::InputField>(
				ctx.container,
				st::settingsBio,
				Ui::InputField::Mode::MultiLine,
				rpl::single(u"One stop word per line"_q),
				MutedWords().join(QChar(kMutedWordsSeparator)));
			const auto raw = field.data();
			raw->changes(
			) | rpl::on_next([=] {
				auto words = QStringList();
				for (const auto &line : raw->getLastText().split(
						QChar(kMutedWordsSeparator),
						Qt::SkipEmptyParts)) {
					words.push_back(line);
				}
				SetMutedWords(words);
			}, raw->lifetime());
			return Settings::Builder::SectionBuilder::WidgetToAdd{
				.widget = std::move(field),
				.margin = st::settingsCheckboxPadding,
			};
		},
		[] {
			return Settings::Builder::SearchEntry{
				.id = u"mygram/filter/words"_q,
				.title = u"Stop words"_q,
				.keywords = { u"words"_q, u"muted"_q },
			};
		});

	builder->addDividerText(rpl::single(
		u"Messages containing any of these words stay in the chat but "
		"produce no desktop notification."_q));
}

class Section final : public Settings::Section<Section> {
public:
	Section(
		QWidget *parent,
		not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override;

private:
	void setupContent();

};

const auto kMeta = Settings::Builder::BuildHelper({
	.id = Section::Id(),
	.parentId = Settings::MainId(),
	.title = &tr::lng_settings_mygram,
	.icon = &st::menuIconStealth,
}, [](Settings::Builder::SectionBuilder &builder) {
	BuildSection(&builder);
});

Section::Section(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Settings::Section<Section>(parent, controller) {
	setupContent();
}

rpl::producer<QString> Section::title() {
	return tr::lng_settings_mygram();
}

void Section::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, kMeta.build);
	Ui::ResizeFitChild(this, content);
}

void ShowArchiveBoxImpl(
		not_null<Ui::GenericBox*> box,
		not_null<Main::Session*> session) {
	box->setTitle(rpl::single(u"MyGram archive"_q));

	const auto layout = box->verticalLayout();
	Ui::AddSkip(layout);

	const auto &entries = session->mygramArchive().recent();
	if (entries.empty()) {
		Ui::AddDividerText(layout, rpl::single(
			u"Nothing archived yet. Turn on \"Keep deleted messages\" "
			"or \"Keep original texts of edited messages\" first."_q));
	} else {
		// Newest first: push() inserts at the front of the deque.
		for (const auto &entry : entries) {
			const auto label = layout->add(object_ptr<Ui::FlatLabel>(
				layout,
				rpl::single(FormatEntry(entry)),
				st::boxLabel));
			label->setSelectable(true);
			Ui::AddSkip(layout, st::boxLittleSkip);
		}
	}

	box->addButton(tr::lng_close(), [=] { box->closeBox(); });
}

} // namespace

Settings::Type SectionId() {
	return Section::Id();
}

void BuildSection(not_null<Settings::Builder::SectionBuilder*> builder) {
	BuildGhostSection(builder);
	builder->addSkip();
	builder->addDivider();
	BuildArchiveSection(builder, builder->session());
	builder->addSkip();
	builder->addDivider();
	BuildFilterSection(builder);
	builder->addSkip();
}

void ShowArchiveBox(
		not_null<Ui::GenericBox*> box,
		not_null<Main::Session*> session) {
	ShowArchiveBoxImpl(box, session);
}

} // namespace MyGram
