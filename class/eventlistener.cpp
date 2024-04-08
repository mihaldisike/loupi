#include "eventlistener.h"

#include "rbk/BoostJson/extra.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/log/log.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"
#include "rbk/misc/executor.h"
#include <QDateTime>
#include <QtCore/QDebug>
#include <thread>

extern DB* mainDB;

namespace bj = boost::json;
using namespace std;

void LXD_WS_Listener::handler() {

	//I do not fully understand how to have a usable tcp connection -.-

	// Start the socat process to listen on port 8444 and forward to the LXD UNIX socket in another thread
	// This is necessary because QWebSocket does not support UNIX sockets
	std::thread listener([]() {
		ExecuteOpt opt;
		opt.isRetarded = true;
		opt.maxTimeInS = 0;
		auto log       = sudo("socat TCP-LISTEN:8444,reuseaddr,fork UNIX-CONNECT:/var/lib/lxd/unix.socket", opt);

		//Address already in use vanished, no idea why
		if (!log.stdErr.isEmpty()) {
			if (log.stdErr.contains("Address already in use")) {
				//qDebug() << "socat already running";
			} else {
				qCritical().noquote() << log.serialize(QString());
				abort();
			}
		}

		log.used = true;
	});

	LXD_WS_Listener wsClient;
	wsClient.startListen(QUrl(QStringLiteral("ws://localhost:8444/1.0/events")));
	listener.join();
}

void LXD_WS_Listener::startListen(const QUrl& url) {
	m_url = url;

	// Connection for successful WebSocket connection
	connect(&m_webSocket, &QWebSocket::connected, this, &LXD_WS_Listener::onConnected);

	// Connection for WebSocket disconnection
	connect(&m_webSocket, &QWebSocket::disconnected, this, &LXD_WS_Listener::closed);

	// Connection for WebSocket errors

	//check if qt > 6.6
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
	connect(&m_webSocket, QOverload<QAbstractSocket::SocketError>::of(&QWebSocket::errorOccurred),
	        this, &LXD_WS_Listener::onError);
#else
	connect(&m_webSocket, QOverload<QAbstractSocket::SocketError>::of(&QWebSocket::error),
	        this, &LXD_WS_Listener::onError);
#endif

	// Optional: Connection for SSL errors, if your WebSocket is using wss://
	connect(&m_webSocket, &QWebSocket::sslErrors, this, &LXD_WS_Listener::onSslErrors);

	// Attempt to open the WebSocket connection
	m_webSocket.open(QUrl(url));
}

void LXD_WS_Listener::onConnected() {
	qDebug() << "WebSocket connected";
	connect(&m_webSocket, &QWebSocket::textMessageReceived,
	        this, &LXD_WS_Listener::onTextMessageReceived);
}

void LXD_WS_Listener::onTextMessageReceived(const QString& raw) {
	static QVector<string> msg2skip = {
	    "Exec mirror websocket started",
	    "Waiting for exec websockets to connect",
	    "Websocket: Started read mirror",
	    "Websocket: Started write mirror",
	    "Exec mirror websocket finished",
	    "Websocket: Stopped write mirror",
	    "Websocket: Stopped read mirror",
	    "Event listener server handler stopped",
	    "Event listener server handler started",
	    "GetInstanceUsage started",
	    "Exec control handler started",
	    "Exec control handler finished",
	    "GetInstanceUsage finished",
	    "Exec control handler started"
	    "Websocket: Sending barrier message",
	    "Instance operation lock inherited for stop",
	    "Websocket: Sending barrier message",
	    "Responding to instance create"};

	error_code  ec;
	SqlComposer sql(mainDB);
	sql.setTable("lxdLog");

	//qDebug().noquote() << "Message received:" << message;
	auto  dc   = parseJson(raw, true);
	auto& json = dc.json.as_object();

	string_view type = json["type"].as_string();

	//asked about that in boost::json slack already
	auto metadataV = json["metadata"];
	auto metadata  = metadataV.as_object();

	{
		auto level  = asString(metadata, "level"sv);
		auto class_ = asString(metadata, "class"sv);
		sql.push("class", class_);
		sql.push("level", level);
	}

	{

		auto message = asString(metadata, "message"sv);
		if (msg2skip.contains(message)) {
			return;
		}

		auto description1 = asString(metadata, "description"sv);

		sql.push("description1", description1);
		sql.push("message", message);
	}

	sql.push("status", asString(metadata, "status"sv));

	{
		auto ptr = metadataV.find_pointer("/resources/instances/0", ec);
		if (ptr) {
			auto s = asString(*ptr);
			auto v = s.find_last_of("/");
			if (v == string::npos) {
				throw ExceptionV2("invalid name for container ? into "s.append(s));
			}
			sql.push("container", s.substr(v + 1));
		}
	}
	if (auto p = metadata.if_contains("context"); p) {
		auto& obj    = p->as_object();
		auto  class2 = asString(obj, "class"sv);
		if (class2 == "websocket") { //is just a repetition
			return;
		}
		auto description2 = asString(obj, "description"sv);
		auto err          = asString(obj, "err"sv);

		auto operation = asString(obj, "operation"sv);

		sql.push("error", err);
		sql.push("description2", description2);
		sql.push("operation", operation);
		sql.push("context", asString(obj, "id"sv));
	} else {
		sql.push("context", asString(metadata, "id"sv));
	}

	//metadata of metadata... why not ?
	if (auto p = metadata.if_contains("metadata"); p) {
		if (!p->is_null()) {
			auto cmd = p->as_object().if_contains("command");
			if (cmd && cmd->is_array()) {
				string command;
				for (auto& v : cmd->as_array()) {
					command.append(v.as_string());
					command.append(" ");
				}
				sql.push("command", command);
			}
		}
	}

	//convert this 2024-01-29T17:55:19.02510295Z into a unix ts
	{
		auto timestamp = QS(json["timestamp"]);
		//we just clip the nanosecond part
		auto v  = timestamp.left(19);
		auto ts = QDateTime::fromString(v, Qt::ISODate).toSecsSinceEpoch();
		auto v2 = timestamp.mid(20);
		v2.chop(1);
		//Absolute mad man in using this time format, pad on right
		auto ts2 = stod(F("{:0<9}", v2));
		sql.push("ts", F("{}.{}", ts, ts2));
	}

	sql.push("type", type);
	sql.push("raw", pretty_print(json));

	mainDB->query(sql.composeInsert());
}

void LXD_WS_Listener::onError(QAbstractSocket::SocketError error) {
	// Log the error
	qCritical() << "Are you sure LXD Is running ??? WebSocket error:" << m_webSocket.errorString() << error;
	//exit(1);
	// Handle the error as needed
}

void LXD_WS_Listener::onSslErrors(const QList<QSslError>& errors) {
	// Log SSL errors
	qCritical() << "WebSocket SSL error:";
	for (const auto& error : errors) {
		qCritical() << error.errorString();
	}
	//exit(1);
	// Handle SSL errors as needed, like ignoring them (be cautious with this approach)
	// m_webSocket.ignoreSslErrors();
}
