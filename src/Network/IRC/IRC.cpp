#include "IRC.h"
#include <QTimer>
#include <QColor>
#include <random>

#include "Model/User.h"

IRC::IRC(QObject* parent) : QObject(parent)
{
    timeout_timer = new QTimer(this);

    connect(&m_socket, &QSslSocket::encrypted, this, [&] {

        sendMsg("CAP REQ :message-tags server-time batch draft/chathistory");

        sendMsg("NICK " + m_nick.nickname());

        sendMsg("USER dinodent 0 * :DinoDent");

    });

    connect(&m_socket, &QSslSocket::readyRead, this, [&] {

        timeout_timer->start(130000);

        while (m_socket.canReadLine()) {

            handleMsg(m_socket.readLine());
        }


    });

	connect(timeout_timer, &QTimer::timeout, this, [&] { 
		
		emit disconnected();

		connectToServ();
	});

    connect(&m_socket, &QSslSocket::disconnected, this, [&] {

        m_joined = false;

        m_historyRequest = HistoryRequest::None;

        m_batchId.clear();
        m_oldestMessageId.clear();

        m_history.clear();

    });
}

void IRC::connectToServ()
{

	if (!m_nick.isValid()) return;

	if (dont_reconnect) return;
	//trying to reconnect every 30 seconds
	timeout_timer->start(30000);

    m_socket.abort();

    m_socket.connectToHostEncrypted(server, port);
}

void IRC::requestHistory()
{
    if (!m_joined) return;

    if (m_historyRequest != HistoryRequest::None) return;

    if (sendMsg("CHATHISTORY LATEST " + channel + " * " + QString::number(historyLimit))){

        m_historyRequest = HistoryRequest::Latest;
    }
}

void IRC::requestOlderHistory()
{
    if (!m_joined) return;

    if (m_historyRequest != HistoryRequest::None) return;

    if (m_oldestMessageId.isEmpty()) return;

    if (sendMsg("CHATHISTORY BEFORE " + channel +
                " msgid=" + m_oldestMessageId + " " + QString::number(historyLimit))) {

        m_historyRequest = HistoryRequest::Older;
    }
}

void IRC::setNames(const std::string& fname, const std::string& lname)
{
	m_nick = Nickname(fname, lname, User::isIncognito());

	dont_reconnect = false;

    if (m_socket.isEncrypted()) {

        sendMsg("NICK " + m_nick.nickname());
    }
    else {

        connectToServ();
    }
}

void IRC::setInvisible(bool invisible)
{
	User::setIncognito(invisible);

    m_nick.setInvisible(invisible);

	sendMsg(QString("NICK ") + m_nick.nickname());
}

void IRC::disconnect()
{
	m_socket.close();

	timeout_timer->stop();

	dont_reconnect = true;
}

void IRC::forceConnect()
{
	m_socket.close();
	
	dont_reconnect = false;

	connectToServ();

}

void IRC::sendMessage(const QString& msg)
{
	if (msg.isEmpty()) return;

	if (!sendMsg(QString("PRIVMSG " + channel + " :" + msg))) {
		return;
	};

	//emmiting signal to add the message to the textEdit

    emit msgRecieved({m_nick, msg, QDateTime::currentDateTime()});
}

ChatMessage IRC::parseChatMessage(const QString& msg, const QDateTime& timestamp)
{
    static const QString delimiter = " PRIVMSG " + channel + " ";

    auto pos = msg.indexOf(delimiter, 0, Qt::CaseInsensitive);

    if (pos == -1) {

        return {};
    }

    Nickname sender(getUserName(msg));

    if (!sender.isValid()) {
       return {};
    }

    QString text = msg.mid(pos + delimiter.size());

    if (text.startsWith(':')) text.remove(0, 1);

    if (text.endsWith("\r\n")) text.chop(2);

    return { sender, text, timestamp };
}

void IRC::handlePrivateMessage(const QString& msg)
{
    auto message = parseChatMessage(msg, QDateTime::currentDateTime());

    if (!message.sender.isValid()) return;

    emit msgRecieved(message);
}

void IRC::handleHistoryMessage(const QString& msg, const QDateTime& timestamp)
{
    auto message = parseChatMessage(msg, timestamp);

    if (!message.sender.isValid()) return;

    m_history.push_back(std::move(message));
}

void IRC::handleTopic(const QString& msg)
{
	static const QString delimiter = channel + " :";

	int msgBegin = msg.indexOf(delimiter, 0) + delimiter.size();

	int msgEnd = msg.indexOf("\r\n", 0);

	QString topic;

	for (int i = msgBegin; i < msgEnd; i++) {
		topic += msg[i];
	}

	emit topicRecieved(topic);
}

void IRC::handleBatch(const QByteArray& args)
{
    const auto token = QString::fromUtf8(args).trimmed().section(' ', 0, 0);

    //beginning of history
    if (token.startsWith('+') && args.contains(" chathistory ")) {

        m_batchId = token.mid(1);

        m_oldestMessageId.clear();

        m_history.clear();

        return;
    }

    //end of history
    if (!m_batchId.isEmpty() && token == "-" + m_batchId) {

        m_batchId.clear();

        const auto request = m_historyRequest;

        m_historyRequest = HistoryRequest::None;

        if (request == HistoryRequest::Latest) {

            emit historyReceived(m_history);
        }

        if (request == HistoryRequest::Older) {

            emit olderHistoryReceived(m_history);
        }

        m_history.clear();
    }
}

void IRC::handleMsg(const QByteArray& line)
{
	
    if (line.startsWith("PING ")) {
        sendMsg("PONG " + QString::fromUtf8(line.mid(5).trimmed()));
		return;
	}

    QByteArray msg_buffer = line;
    QString messageId;
    QString batchId;
    QDateTime timestamp;

    //parsing IRCv3 tags
    if (msg_buffer.startsWith('@')) {

        auto pos = msg_buffer.indexOf(' ');

        if (pos == -1) return;

        const auto tags = msg_buffer.mid(1, pos - 1).split(';');

        for (const auto& tag : tags) {

            if (tag.startsWith("time=")) {

                timestamp = QDateTime::fromString(
                                QString::fromUtf8(tag.mid(5)),
                                Qt::ISODateWithMs
                                ).toLocalTime();
            }

            if (tag.startsWith("msgid=")) {

                messageId = QString::fromUtf8(tag.mid(6));
            }

            if (tag.startsWith("batch=")) {

                batchId = QString::fromUtf8(tag.mid(6));
            }
        }

        msg_buffer.remove(0, pos + 1);
    }

    //parsing command
    auto begin = msg_buffer.startsWith(':')
                     ? msg_buffer.indexOf(' ') + 1
                     : 0;

    auto end = msg_buffer.indexOf(' ', begin);

    QString command = QString::fromUtf8(
        msg_buffer.mid(begin, end - begin).trimmed()
        );

    if (command == "FAIL" && msg_buffer.contains(" FAIL CHATHISTORY ")) {

        m_historyRequest = HistoryRequest::None;

        m_batchId.clear();
        m_history.clear();

        return;
    }

    //welcome message
    if (command == "001") {
		currentUsers = 0;
		m_userList.clear();
        sendMsg("JOIN " + channel);
        return;
    }

	//nick collision
	if (command == "433" || command == "436"){
		m_nick.rehashNickname();
		sendMsg(QString("NICK ") + m_nick.nickname());
		return;
	}

    //handling user list
    if (command == "353") {
        handleUserList(msg_buffer);
        return;
    }

    //end of user list. user is joined.
    if (command ==  "366") {
        emit userListChanged(m_userList);

        if (!m_joined) {

            m_joined = true;

            requestHistory();
        }

        return;
    }

	if (command == "JOIN") {

		auto nick = getUserName(msg_buffer);

		if (nick == m_nick.nickname()) return;
		m_userList.push_back(getUserName(msg_buffer));
		emit userListChanged(m_userList);
		return;
	}

	if (command == "PART" || command == "QUIT") {
		
		auto userName = getUserName(msg_buffer);

		for (int i = 0; i < m_userList.size(); i++) {
			if (userName == m_userList[i].nickname())
			{
				m_userList.erase(m_userList.begin() + i);
				break;
			}
		}

		emit userListChanged(m_userList);
		return;
	}

	if (command == "332" || command == "TOPIC") {

		handleTopic(msg_buffer);
		return;
	}

    if (command == "NICK") {
		handleNickchange(msg_buffer);
		emit userListChanged(m_userList);
	};

    if (command == "CAP") {

        if (msg_buffer.contains(" ACK ") || msg_buffer.contains(" NAK ")) {

            sendMsg("CAP END");
        }

        return;
    }

    if (command == "BATCH") {

        handleBatch(msg_buffer.mid(end + 1));

        return;
    }

    //handling historical messages
    if (!batchId.isEmpty()) {

        if (batchId == m_batchId && command == "PRIVMSG") {

            if (m_oldestMessageId.isEmpty()) {

                m_oldestMessageId = messageId;
            }

            handleHistoryMessage(msg_buffer, timestamp);
        }

        return;
    }

    //handling chat messages:

    if (command == "PRIVMSG") {
        handlePrivateMessage(msg_buffer);
        return;
    }
}

bool IRC::sendMsg(const QString& str)
{
	int result = m_socket.write((str + "\r\n").toUtf8());

	if (result != -1) return true;

	m_userList.clear();

	emit disconnected();

	connectToServ();

	return false;
}

void IRC::handleUserList(const QString& msg)
{
    static const QString delimiter = channel + " :";

    auto pos = msg.indexOf(delimiter);

    if (pos == -1) return;

    const auto names = msg.mid(pos + delimiter.size())
                           .trimmed()
                           .split(' ', Qt::SkipEmptyParts);

    for (auto name : names) {

        //remove IRC privilege prefixes
        while (!name.isEmpty() && QStringLiteral("~&@%+").contains(name.front())) {

            name.remove(0, 1);
        }

        if (name.isEmpty()) continue;

        Nickname nick = name == m_nick.nickname() ?
                            m_nick : Nickname(name);

        if (!nick.isValid()) continue;

        m_userList.push_back(nick);
    }
}

void IRC::handleNickchange(const QString& msg)
{
	auto oldNick = getUserName(msg);

	static const QString delimiter = " NICK ";

	int msgBegin = msg.indexOf(delimiter, 0) + delimiter.size();

	int msgEnd = msg.indexOf("\r\n", 0);

	QString newNick;

	for (int i = msgBegin; i < msgEnd; i++) {
		newNick += msg[i];
	}

	for (auto& n : m_userList) {

		if (n.nickname() == oldNick) {
			n = newNick == m_nick.nickname() ?
				m_nick : newNick;

			return;
		}
	}

	m_userList.push_back(newNick);
	
}

QString IRC::getUserName(const QString& msg)
{
	QString result;

	for (auto c : msg)
	{
		if (c == ':') continue;

		if (c == '!') break;

		result += c;
	}

	return result;
}
