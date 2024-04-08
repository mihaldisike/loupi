#ifndef HOME_ROY_PUBLIC_DITER_CLASS_EVENTLISTENER_H
#define HOME_ROY_PUBLIC_DITER_CLASS_EVENTLISTENER_H

#include <QtCore/QObject>
#include <QtWebSockets/QWebSocket>

class LXD_WS_Listener : public QObject {
	Q_OBJECT
      public:
	static void handler();

      private:
	LXD_WS_Listener() = default;
	void startListen(const QUrl& url);

      Q_SIGNALS:
	void closed();

      private Q_SLOTS:
	void onConnected();
	void onTextMessageReceived(const QString& message);
	void onError(QAbstractSocket::SocketError error);
	void onSslErrors(const QList<QSslError>& errors);

      private:
	QWebSocket m_webSocket;
	QUrl       m_url;
};

#endif // HOME_ROY_PUBLIC_DITER_CLASS_EVENTLISTENER_H
