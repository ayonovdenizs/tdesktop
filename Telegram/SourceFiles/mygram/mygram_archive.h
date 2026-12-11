/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "data/data_msg_id.h"

#include <QtCore/QDateTime>
#include <QtCore/QString>

#include <deque>

class HistoryItem;
class PeerData;

namespace Main {
class Session;
} // namespace Main

namespace MyGram {

struct ArchivedMessage {
	FullMsgId id;
	PeerId peerId = 0;
	PeerId fromId = 0;
	MsgId topicRootId = 0;
	QByteArray peerName;
	QByteArray text;
	QDateTime date;
	QDateTime archivedAt;
	bool edited = false;
	bool outgoing = false;
};

// Keeps a local copy of every deleted or edited message of the account,
// so it can be browsed and restored in the UI. Stored in a per-account
// JSON file inside the working directory, independent of the server.
class Archive final {
public:
	explicit Archive(not_null<Main::Session*> session);
	~Archive();

	void addDeleted(not_null<HistoryItem*> item);
	void addEdited(not_null<HistoryItem*> item);

	[[nodiscard]] const std::deque<ArchivedMessage> &recent() const {
		return _recent;
	}
	[[nodiscard]] std::vector<ArchivedMessage> lookup(
		PeerId peerId,
		const QString &query) const;

	void clear();

private:
	void load();
	void save() const;
	void push(ArchivedMessage message);
	[[nodiscard]] QString filePath() const;

	const not_null<Main::Session*> _session;
	std::deque<ArchivedMessage> _recent;
	bool _loaded = false;
	bool _dirty = false;

};

} // namespace MyGram
