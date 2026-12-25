#pragma once
#include <string>
#include <QSslSocket>
#include "Nickname.h"
#include <QTimer>
#include <QDateTime>

struct ChatMessage {

    Nickname sender;
    QString text;
    QDateTime timestamp;
};

class IRC : public QObject {

    Q_OBJECT

    static inline const QString channel = "#DinoDent";
    static inline const QString server = "irc.dinodent.bg";
    static constexpr quint16 port = 6697;
    static constexpr int historyLimit = 20;

    enum class HistoryRequest {None, Latest, Older};

    HistoryRequest m_historyRequest = HistoryRequest::None;

    QSslSocket m_socket;
    
    Nickname m_nick;

    QString m_batchId;

    std::vector<ChatMessage> m_history;

    QTimer* timeout_timer;

    bool dont_reconnect = true;

    bool m_joined = false;

    QString m_oldestMessageId;

    int currentUsers = 0;
    std::vector<Nickname> m_userList;

    void handleMsg(const QByteArray& line);
    bool sendMsg(const QString& str);

    void handleUserList(const QString& msg);
    void handleNickchange(const QString& msg);

    QString getUserName(const QString& msg);
    ChatMessage parseChatMessage(const QString& msg, const QDateTime& timestamp);
    void handlePrivateMessage(const QString& msg);
    void handleHistoryMessage(const QString& msg, const QDateTime& timestamp);
    void handleTopic(const QString& msg);
    void handleBatch(const QByteArray& args);

    void connectToServ();

public:

    IRC(QObject* parent = nullptr);

	void setNames(const std::string& fname, const std::string& lname);
    void setInvisible(bool invisible);
    void sendMessage(const QString& msg);
    void requestHistory();
    void requestOlderHistory();
    void disconnect();
    void forceConnect();
    bool isJoined() { return m_joined; }

signals:
    void userListChanged(const std::vector<Nickname> usrList);

    void joined();

    void topicRecieved(const QString& topic);
    void historyReceived(const std::vector<ChatMessage>& messages);
    void olderHistoryReceived(const std::vector<ChatMessage>& messages);

    void msgRecieved(const ChatMessage& msg);

    void disconnected();
};
