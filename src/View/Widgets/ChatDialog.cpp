#include "ChatDialog.h"

#include <QScrollBar>

#include "DinoDent.h"
#include "Network/IRC/IRC.h"
#include "Network/IRC/IRCInterface.h"
#include "Model/User.h"
#include "View/GlobalFunctions.h"

#include <QTextCursor>
#include <QTextDocument>
#include <QTextCharFormat>
#include <QSignalBlocker>
#include <QWheelEvent>

#include <QAbstractTextDocumentLayout>

ChatDialog::ChatDialog(DinoDent* parent) : QDialog(parent)
{
	ui.setupUi(this);

	ui.textBrowser->viewport()->installEventFilter(this);
	
	setWindowTitle("IRC чат");
	setWindowIcon(QIcon(":/icons/icon_mirc.png"));

	setWindowFlag(Qt::WindowMaximizeButtonHint);

	//default user color
	colorTable.push_back(QColor(2, 127, 128).name());

	for (int i = 1; i < 1000; i++) {

		colorTable.push_back(

			QColor::fromHsv(
				(double)i * 360.0 / (double)1000,
				255,
				128
			).name()
		);
	}

	connect(&IRCInterface::getClient(), &IRC::topicRecieved, this, [&](const QString& topic) {

		if (topic == m_topic) return; //just reconnecting

		if (m_topic.size()) //if it isn't the initial topic
		{
			if (!isVisible()) {
				static_cast<DinoDent*>(this->parent())->setIrcIconAlert(true);
			}
		}

		m_topic = topic;

        if (!IRCInterface::getClient().isJoined()) return;

		const QString separator = "<br>___________________________________________________________________________<br><br>";

		appendText(separator + topic + separator);

	});


	connect(&IRCInterface::getClient(), &IRC::userListChanged, this, [&](const std::vector<Nickname>& usrList) {

		QString label = "Потребители онлайн: ";
		label += QString::number(usrList.size());

		ui.countLabel->setText(label);

		ui.usrList->clear();

		for (auto& u : usrList) {

			if (!u.isValid()) continue;

			if (u.isInvisible()) continue;

			QListWidgetItem *i = new QListWidgetItem(u.parsedName());
			i->setForeground(QColor(colorTable[u.hash()]));

			//setting bold font to user
			if (u.isCurrentUser()) {
				auto font = i->font();
				font.setBold(true);
				i->setFont(font);
			}

			u.isCurrentUser() ? 
					ui.usrList->insertItem(0, i)
					:
					ui.usrList->addItem(i);
		
		}

		ui.usrList->sortItems();
	});

    connect(&IRCInterface::getClient(), &IRC::disconnected, this, [&] {
		ui.countLabel->setText("Няма връзка със сървъра");
		ui.usrList->clear();
	});

    connect(&IRCInterface::getClient(), &IRC::historyReceived, this, [&](const std::vector<ChatMessage>& messages) {

        displayHistory(messages, false);

        if (!m_topic.isEmpty()) {

            const QString separator = "<br>___________________________________________________________________________<br><br>";

            appendText(separator + m_topic + separator);

            scrollToBottom();
        }

    });

    connect(&IRCInterface::getClient(), &IRC::olderHistoryReceived, this, [&](const std::vector<ChatMessage>& messages) {

        auto* view = ui.textBrowser;
        auto* bar = view->verticalScrollBar();

        const int before = view->document()->characterCount();

        displayHistory(messages, true);
    });

    connect(&IRCInterface::getClient(), &IRC::msgRecieved, this, [&](const ChatMessage& message) {

        if (!message.sender.isValid()) return;

        if (!m_hasMessages) {

            displayHistory({ message }, false);
        }
        else {

            appendText(formatSeparator(message.timestamp) + formatMessage(message));
        }

        if (!isVisible()) {

            static_cast<DinoDent*>(this->parent())->setIrcIconAlert(true);
        }

    });

	connect(ui.sendButton, &QPushButton::clicked, [&] {
		IRCInterface::getClient().sendMessage(ui.lineEdit->text());
		ui.lineEdit->clear();
		ui.lineEdit->setFocus();
	});

	connect(ui.invisibleCheck, &QCheckBox::clicked, this, [&](bool checked) {
		IRCInterface::getClient().setInvisible(checked);
	});

	ui.lineEdit->setFocus();
}

void ChatDialog::openAndConnect()
{
    auto& irc = IRCInterface::getClient();

    if (irc.isJoined()) {

        irc.requestHistory();
    }
    else {

        irc.forceConnect();
    }

    exec();
}

void ChatDialog::displayHistory(const std::vector<ChatMessage>& messages, bool older)
{
    auto* view = ui.textBrowser;
    auto* bar = view->verticalScrollBar();

    const bool prepend = older && m_hasMessages;

    if (older && messages.empty()) return;

    const auto previousFirst = m_firstMessageTime;
    const auto previousLast = m_lastMessageTime;

    // Format only this page. Recompute the separator where the two pages meet.
    m_lastMessageTime = {};

    QString header;
    QString html;

    QDateTime firstTime;

    for (const auto& message : messages) {

        if (!message.sender.isValid()) continue;

        if (html.isEmpty()) {

            firstTime = message.timestamp;
            header = formatSeparator(firstTime);
        }
        else {

            html += "<br>";
            html += formatSeparator(message.timestamp);
        }

        html += formatMessage(message);
    }

    if (older && html.isEmpty()) {

        m_lastMessageTime = previousLast;
        return;
    }

    if (prepend) {

        html += "<br>";
        html += formatSeparator(previousFirst);

        m_lastMessageTime = previousLast;
    }

    auto* layout = view->document()->documentLayout();

    const int oldHeight = qRound(layout->documentSize().height());
    const int oldPosition = bar->value();

    if (!prepend) view->clear();

    QTextCursor cursor(view->document());

    cursor.beginEditBlock();

    if (prepend) {

        // Keep the topic and every existing message. Replace only the old date header.
        cursor.setPosition(m_historyStart);
        cursor.setPosition(m_firstMessagePosition, QTextCursor::KeepAnchor);
        cursor.removeSelectedText();
    }
    else {

        m_historyStart = cursor.position();
    }

    cursor.setCharFormat(QTextCharFormat());

    if (!header.isEmpty()) cursor.insertHtml(header);

    m_firstMessagePosition = cursor.position();
    m_firstMessageTime = firstTime;
    m_hasMessages = !html.isEmpty();

    if (m_hasMessages) cursor.insertHtml(html);

    cursor.endEditBlock();

    if (prepend) {

        // Reveal part of the older page and keep some familiar lines in view.
        const int addedHeight = qRound(layout->documentSize().height()) - oldHeight;
        const int reveal = view->viewport()->height() / 2;

        bar->setValue(oldPosition + qMax(0, addedHeight - reveal));
    }
    else {

        scrollToBottom();
    }
}

void ChatDialog::appendText(const QString& text)
{
    auto* bar = ui.textBrowser->verticalScrollBar();

    const int position = bar->value();
    const bool atBottom = position == bar->maximum();

    ui.textBrowser->append(text);

    if (atBottom) scrollToBottom();
    else bar->setValue(position);
}

void ChatDialog::scrollToBottom()
{
	if (ui.textBrowser->verticalScrollBar()) {
		ui.textBrowser->verticalScrollBar()->setValue(
			ui.textBrowser->verticalScrollBar()->maximum());
	}
}

bool ChatDialog::event(QEvent* e)
{
	if (e->type() == QEvent::Show) {
		QSignalBlocker b(ui.invisibleCheck);
		ui.invisibleCheck->setChecked(User::isIncognito());
	}

	return QDialog::event(e);
}

QString ChatDialog::formatMessage(const ChatMessage& message) const
{
    const auto& nick = message.sender;

    QString result = "<font color=\"";
    result += colorTable[nick.hash()];
    result += "\"><b>";
    result += nick.parsedName().toHtmlEscaped();
    result += "</b>: ";
    result += linkify(message.text);
    result += "</font>";

    return result;
}

QString ChatDialog::formatSeparator(const QDateTime& timestamp)
{
    if (!timestamp.isValid()) return {};

    QString separator;

    //first message or different day
    if (!m_lastMessageTime.isValid() ||
        m_lastMessageTime.date() != timestamp.date()) {

        separator = "<br><font color=\"#777777\"><i>• ";
        separator += timestamp.date().toString("dd.MM.yyyy");
        separator += " •</i></font><br><br>";
    }

    //30 minutes of inactivity
    else if (m_lastMessageTime.secsTo(timestamp) >= 1800) {

        separator = "<br>";
    }

    m_lastMessageTime = timestamp;

    return separator;
}

bool ChatDialog::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() == QEvent::Wheel && watched == ui.textBrowser->viewport()) {

        auto* wheel = static_cast<QWheelEvent*>(event);

        const bool up = wheel->pixelDelta().y() > 0 || wheel->angleDelta().y() > 0;

        if (up && !m_scrollCheckQueued) {

            m_scrollCheckQueued = true;

            // Check after QTextBrowser processes the wheel movement, even if
            // the entire document fits and the scrollbar never changes.
            QMetaObject::invokeMethod(this, [this] {

                m_scrollCheckQueued = false;

                auto* bar = ui.textBrowser->verticalScrollBar();

                if (!isVisible() || bar->value() != bar->minimum()) return;

                IRCInterface::getClient().requestOlderHistory();

            }, Qt::QueuedConnection);
        }
    }

    return QDialog::eventFilter(watched, event);
}

ChatDialog::~ChatDialog()
{

}

