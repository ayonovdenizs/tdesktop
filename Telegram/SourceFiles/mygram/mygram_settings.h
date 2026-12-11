/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "base/const_string.h"

#include <QtCore/QStringList>

namespace MyGram {

namespace Keys {

inline constexpr auto kSendReadMessages = "mygram_send_read_messages"_cs;
inline constexpr auto kSendOnlineStatus = "mygram_send_online_status"_cs;
inline constexpr auto kSendTyping = "mygram_send_typing"_cs;
inline constexpr auto kKeepDeletedMessages = "mygram_keep_deleted"_cs;
inline constexpr auto kKeepEditedMessages = "mygram_keep_edited"_cs;
inline constexpr auto kMutedWords = "mygram_muted_words"_cs;

} // namespace Keys

inline constexpr auto kMutedWordsSeparator = '\n';

// Ghost mode: nothing below is sent to the server when disabled.

[[nodiscard]] bool SendReadMessages();
void SetSendReadMessages(bool value);

[[nodiscard]] bool SendOnlineStatus();
void SetSendOnlineStatus(bool value);

[[nodiscard]] bool SendTyping();
void SetSendTyping(bool value);

// Local archive.

[[nodiscard]] bool KeepDeletedMessages();
void SetKeepDeletedMessages(bool value);

[[nodiscard]] bool KeepEditedMessages();
void SetKeepEditedMessages(bool value);

// Notification filter.

[[nodiscard]] QStringList MutedWords();
void SetMutedWords(const QStringList &words);

// True if notifications for a message with this text must be suppressed.
[[nodiscard]] bool IsMutedText(const QString &text);

} // namespace MyGram
