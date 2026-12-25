#pragma once

#include <QDialog>
#include <QDateTime>
#include <vector>

#include "ui_ChatDialog.h"

class DinoDent;
struct ChatMessage;

class ChatDialog : public QDialog
{
	Q_OBJECT

	QString m_topic;

	std::vector<QString> colorTable;

	QDateTime m_firstMessageTime;
	QDateTime m_lastMessageTime;

	int m_historyStart = 0;
	int m_firstMessagePosition = 0;
	bool m_hasMessages = false;
	bool m_scrollCheckQueued = false;

	void appendText(const QString& text);
	void scrollToBottom();

	void displayHistory(const std::vector<ChatMessage>& messages, bool older);

	QString formatMessage(const ChatMessage& message) const;
	QString formatSeparator(const QDateTime& timestamp);

	bool event(QEvent* e) override;
	bool eventFilter(QObject* watched, QEvent* event) override;

public:

	ChatDialog(DinoDent* parent);

	void openAndConnect();

	~ChatDialog() override;

private:

	Ui::ChatDialogClass ui;
};
