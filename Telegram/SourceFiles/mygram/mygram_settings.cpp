/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "mygram/mygram_settings.h"

#include "core/application.h"
#include "core/core_settings.h"

namespace MyGram {
namespace {

[[nodiscard]] bool ReadBool(std::string_view key, bool fallback) {
	return Core::App().settings().readPref<bool>(key, fallback);
}

void WriteBool(std::string_view key, bool value) {
	Core::App().settings().writePref<bool>(key, value);
	Core::App().saveSettingsDelayed();
}

} // namespace

bool SendReadMessages() {
	return ReadBool(Keys::kSendReadMessages, true);
}

void SetSendReadMessages(bool value) {
	WriteBool(Keys::kSendReadMessages, value);
}

bool SendOnlineStatus() {
	return ReadBool(Keys::kSendOnlineStatus, true);
}

void SetSendOnlineStatus(bool value) {
	WriteBool(Keys::kSendOnlineStatus, value);
}

bool SendTyping() {
	return ReadBool(Keys::kSendTyping, true);
}

void SetSendTyping(bool value) {
	WriteBool(Keys::kSendTyping, value);
}

bool KeepDeletedMessages() {
	return ReadBool(Keys::kKeepDeletedMessages, false);
}

void SetKeepDeletedMessages(bool value) {
	WriteBool(Keys::kKeepDeletedMessages, value);
}

bool KeepEditedMessages() {
	return ReadBool(Keys::kKeepEditedMessages, false);
}

void SetKeepEditedMessages(bool value) {
	WriteBool(Keys::kKeepEditedMessages, value);
}

QStringList MutedWords() {
	const auto stored = Core::App().settings().readPref<QByteArray>(
		Keys::kMutedWords,
		QByteArray());
	if (stored.isEmpty()) {
		return {};
	}
	auto result = QStringList();
	for (const auto &word : QString::fromUtf8(stored).split(
			QChar(kMutedWordsSeparator),
			Qt::SkipEmptyParts)) {
		const auto trimmed = word.trimmed();
		if (!trimmed.isEmpty()) {
			result.push_back(trimmed);
		}
	}
	return result;
}

void SetMutedWords(const QStringList &words) {
	auto clean = QStringList();
	for (const auto &word : words) {
		const auto trimmed = word.trimmed();
		if (!trimmed.isEmpty()) {
			clean.push_back(trimmed);
		}
	}
	Core::App().settings().writePref<QByteArray>(
		Keys::kMutedWords,
		clean.join(QChar(kMutedWordsSeparator)).toUtf8());
	Core::App().saveSettingsDelayed();
}

bool IsMutedText(const QString &text) {
	if (text.isEmpty()) {
		return false;
	}
	const auto words = MutedWords();
	if (words.isEmpty()) {
		return false;
	}
	for (const auto &word : words) {
		if (text.contains(word, Qt::CaseInsensitive)) {
			return true;
		}
	}
	return false;
}

} // namespace MyGram
