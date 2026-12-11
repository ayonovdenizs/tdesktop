/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "mygram/mygram_archive.h"

#include "data/data_peer.h"
#include "data/data_session.h"
#include "history/history.h"
#include "history/history_item.h"
#include "main/main_session.h"
#include "settings.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QSaveFile>

namespace MyGram {
namespace {

constexpr auto kMaxRecent = 500;
constexpr auto kMaxPerPeerLookup = 200;

[[nodiscard]] QString ArchiveDirectory() {
	return cWorkingDir() + u"mygram/"_q;
}

[[nodiscard]] QString ArchiveFileName(uint64 userId) {
	return u"archive_"_q + QString::number(userId) + u".json"_q;
}

[[nodiscard]] QByteArray ToUtf8(const QString &value) {
	return value.toUtf8();
}

} // namespace

Archive::Archive(not_null<Main::Session*> session)
: _session(session) {
	load();
}

Archive::~Archive() {
	if (_dirty) {
		save();
	}
}

QString Archive::filePath() const {
	return ArchiveDirectory() + ArchiveFileName(_session->userId().bare);
}

void Archive::load() {
	if (_loaded) {
		return;
	}
	_loaded = true;
	const auto file = QFile(filePath());
	if (!file.open(QIODevice::ReadOnly)) {
		return;
	}
	const auto document = QJsonDocument::fromJson(file.readAll());
	if (!document.isObject()) {
		return;
	}
	const auto array = document.object().value(u"messages"_q).toArray();
	_recent.clear();
	for (const auto &value : array) {
		const auto object = value.toObject();
		auto message = ArchivedMessage();
		message.peerId = PeerId(object.value(u"peerId"_q).toVariant().toULongLong());
		message.id = FullMsgId(
			message.peerId,
			MsgId(object.value(u"msgId"_q).toVariant().toLongLong()));
		message.fromId = PeerId(object.value(u"fromId"_q).toVariant().toULongLong());
		message.topicRootId = MsgId(
			object.value(u"topicRootId"_q).toVariant().toLongLong());
		message.peerName = object.value(u"peerName"_q).toString().toUtf8();
		message.text = object.value(u"text"_q).toString().toUtf8();
		message.date = QDateTime::fromSecsSinceEpoch(
			object.value(u"date"_q).toVariant().toLongLong());
		message.archivedAt = QDateTime::fromSecsSinceEpoch(
			object.value(u"archivedAt"_q).toVariant().toLongLong());
		message.edited = object.value(u"edited"_q).toBool();
		message.outgoing = object.value(u"outgoing"_q).toBool();
		if (message.id.msg) {
			_recent.push_back(std::move(message));
		}
	}
}

void Archive::save() const {
	auto directory = QDir(ArchiveDirectory());
	if (!directory.exists() && !directory.mkpath(u"."_q)) {
		return;
	}
	auto array = QJsonArray();
	for (const auto &message : _recent) {
		auto object = QJsonObject();
		object.insert(u"peerId"_q, QString::number(message.peerId.value));
		object.insert(u"msgId"_q, QString::number(message.id.msg.bare));
		object.insert(u"fromId"_q, QString::number(message.fromId.value));
		object.insert(u"topicRootId"_q, QString::number(message.topicRootId.bare));
		object.insert(u"peerName"_q, QString::fromUtf8(message.peerName));
		object.insert(u"text"_q, QString::fromUtf8(message.text));
		object.insert(u"date"_q, double(message.date.toSecsSinceEpoch()));
		object.insert(u"archivedAt"_q, double(message.archivedAt.toSecsSinceEpoch()));
		object.insert(u"edited"_q, message.edited);
		object.insert(u"outgoing"_q, message.outgoing);
		array.push_back(object);
	}
	auto document = QJsonDocument();
	auto root = QJsonObject();
	root.insert(u"messages"_q, array);
	document.setObject(root);

	auto file = QSaveFile(filePath());
	if (!file.open(QIODevice::WriteOnly)) {
		return;
	}
	file.write(document.toJson(QJsonDocument::Compact));
	file.commit();
}

void Archive::push(ArchivedMessage message) {
	if (!message.id.msg || message.text.isEmpty()) {
		return;
	}
	message.archivedAt = QDateTime::currentDateTime();
	for (auto i = begin(_recent); i != end(_recent);) {
		if (i->id == message.id) {
			i = _recent.erase(i);
		} else {
			++i;
		}
	}
	_recent.push_front(std::move(message));
	while (int(_recent.size()) > kMaxRecent) {
		_recent.pop_back();
	}
	_dirty = true;
	save();
}

void Archive::addDeleted(not_null<HistoryItem*> item) {
	if (!item->isRegular() || item->isEphemeral() || item->isScheduled()) {
		return;
	}
	const auto history = item->history();
	const auto peer = history->peer;
	auto message = ArchivedMessage();
	message.id = item->fullId();
	message.peerId = peer->id;
	message.fromId = item->from()->id;
	message.topicRootId = item->topicRootId();
	message.peerName = ToUtf8(peer->name());
	message.text = item->originalText().text.toUtf8();
	message.date = QDateTime::fromSecsSinceEpoch(item->date());
	message.outgoing = item->out();
	push(std::move(message));
}

void Archive::addEdited(not_null<HistoryItem*> item) {
	if (!item->isRegular() || item->isEphemeral() || item->isScheduled()) {
		return;
	}
	const auto history = item->history();
	const auto peer = history->peer;
	auto message = ArchivedMessage();
	message.id = item->fullId();
	message.peerId = peer->id;
	message.fromId = item->from()->id;
	message.topicRootId = item->topicRootId();
	message.peerName = ToUtf8(peer->name());
	message.text = item->originalText().text.toUtf8();
	message.date = QDateTime::fromSecsSinceEpoch(item->date());
	message.outgoing = item->out();
	message.edited = true;
	push(std::move(message));
}

std::vector<ArchivedMessage> Archive::lookup(
		PeerId peerId,
		const QString &query) const {
	auto result = std::vector<ArchivedMessage>();
	const auto filter = query.trimmed();
	for (const auto &message : _recent) {
		if (peerId && message.peerId != peerId) {
			continue;
		}
		if (!filter.isEmpty()) {
			const auto text = QString::fromUtf8(message.text);
			const auto name = QString::fromUtf8(message.peerName);
			if (!text.contains(filter, Qt::CaseInsensitive)
				&& !name.contains(filter, Qt::CaseInsensitive)) {
				continue;
			}
		}
		result.push_back(message);
		if (int(result.size()) >= kMaxPerPeerLookup) {
			break;
		}
	}
	return result;
}

void Archive::clear() {
	_recent.clear();
	_dirty = true;
	save();
}

} // namespace MyGram
