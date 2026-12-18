#include "DinoDent.h"

#include <QAction>
#include <QMenu>

#include <QPixmap>
#include <QFileDialog>
#include <QFontDatabase>
#include <QShortcut>
#include <QStatusBar>
#include <QTimer>
#include <QDesktopServices>

#include "Presenter/MainPresenter.h"

#include "View/Theme.h"
#include "View/Widgets/GlobalWidgets.h"
#include "View/Widgets/AboutDialog.h"
#include "View/Widgets/SplashScreen.h"
#include "View/Widgets/notificationlistdialog.h"

#include "Game/GameWidget.h"
#include "Game/AssetLoader.h"
#include "Game/PixelFont.h"

#include "Model/User.h"
#include "Model/User.h"

#include "Database/DbNotification.h"

#include "ChatDialog.h"
#include "src/Version.h"

#ifdef Q_OS_WIN
#include <QWindow>
#include <windows.h>
#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")
#endif

DinoDent::DinoDent(QWidget* parent)
    : QMainWindow(parent)
{
    ui.setupUi(this);

    ui.statusBar->hide();

	ui.stackedWidget->widget(0)->setAttribute(Qt::WA_NativeWindow); //prevents sfml glitching cursor on windows
    
    setWindowState(Qt::WindowMaximized);

    m_chatDialog = new ChatDialog(this);

    GlobalWidgets::mainWindow = this;
    GlobalWidgets::statusBar = statusBar();

    statusBar()->setStyleSheet("font-weight: bold; color:" + Theme::colorToString(Theme::fontTurquoiseClicked));

    QAction* settingsAction = new QAction("Настройки");
    settingsAction->setIcon(QIcon(":/icons/icon_settings.png"));
    QAction* exitAction = new QAction("Изход");
    exitAction->setIcon(QIcon(":/icons/icon_remove.png"));
    QAction* substituteAction = new QAction("Добави заместващ ЛДМ");
    substituteAction->setIcon(QIcon(":/icons/icon_user.png"));

    userMenu = new QMenu(this);
    userMenu->addAction(settingsAction);
    userMenu->addAction(substituteAction);
    userMenu->addAction(exitAction);
    userMenu->setStyleSheet(Theme::getPopupMenuStylesheet());

    //setting global shortcuts
    auto shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_S), this);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    QObject::connect(shortcut, &QShortcut::activated, [&] { MainPresenter::get().save(); });

    shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_P), this);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    QObject::connect(shortcut, &QShortcut::activated, [&] { MainPresenter::get().printPressed(); });

    shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_O), this);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    QObject::connect(shortcut, &QShortcut::activated, [&] { MainPresenter::get().showBrowser(); });

    shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_N), this);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    QObject::connect(shortcut, &QShortcut::activated, [&] { MainPresenter::get().newAmbPressed(); });

    shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_M), this);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    QObject::connect(shortcut, &QShortcut::activated, [&] { MainPresenter::get().newPerioPressed(); });

    shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_I), this);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    QObject::connect(shortcut, &QShortcut::activated, [&] { MainPresenter::get().newInvoicePressed(); });

    shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_R), this);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    QObject::connect(shortcut, &QShortcut::activated, [&] { MainPresenter::get().newPrescriptionPressed(); });

    shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_T), this);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    QObject::connect(shortcut, &QShortcut::activated, [&] { MainPresenter::get().pdfPressed(); });

    shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_L), this);
    shortcut->setContext(Qt::WidgetWithChildrenShortcut);
    QObject::connect(shortcut, &QShortcut::activated, [&] { MainPresenter::get().newTreatmentPlan(); });

    //setting buttons
    ui.newButton->setIcon(QIcon(":/icons/icon_sheet.png"));
    ui.perioButton->setIcon(QIcon(":/icons/icon_periosheet.png"));
    ui.perscrButton->setIcon(QIcon(":/icons/icon_prescr.png"));
    ui.saveButton->setIcon(QIcon(":/icons/icon_save.png"));
    ui.browserButton->setIcon(QIcon(":/icons/icon_open.png"));
    ui.printButton->setIcon(QIcon(":/icons/icon_print.png"));
    ui.pisButton->setIcon(QIcon(":/icons/icon_nhif.png"));
    ui.settingsButton->setIcon(QIcon(":/icons/icon_settings.png"));
    ui.planButton->setIcon(QIcon(":/icons/icon_plan.png"));
    ui.statisticButton->setIcon(QIcon(":/icons/icon_statistic.png"));
    ui.calendarButton->setIcon(QIcon(":/icons/icon_calendar.png"));
    ui.invoiceButton->setIcon(QIcon(":/icons/icon_invoice.png"));
    ui.aboutButton->setIcon(QIcon(":/icons/icon_question.png"));
    ui.mircButton->setIcon(QIcon(":/icons/icon_mirc.png"));
    ui.notifButton->setIcon(QIcon(":/icons/icon_bell.png"));
    ui.pdfButton->setIcon(QIcon(":/icons/icon_pdf.png"));
    ui.donateButton->setIcon(QIcon(":/icons/icon_donate.png"));
	ui.gameButton->setIcon(QIcon(":/icons/icon_dino.png"));
	ui.gameButton->fillWholeButton = true;
	ui.notifButton->setIconMode(IconButton::MONOCHROME);
	ui.mircButton->setIconMode(IconButton::MONOCHROME);

    Theme::applyShadow(ui.donateButton);
    
    connect(ui.donateButton, &QPushButton::clicked, [&] { QDesktopServices::openUrl(QUrl("https://dinodent.bg/donate/", QUrl::TolerantMode)); });
    connect(ui.newButton, &QPushButton::clicked, [&] { MainPresenter::get().newAmbPressed(); });
    connect(ui.saveButton, &QPushButton::clicked, [&] { MainPresenter::get().save(); });
    connect(ui.browserButton, &QPushButton::clicked, [&] { MainPresenter::get().showBrowser(); });
    connect(ui.perscrButton, &QPushButton::clicked, [&] { MainPresenter::get().newPrescriptionPressed(); });
    connect(ui.printButton, &QPushButton::clicked, [&] { MainPresenter::get().printPressed(); });
    connect(ui.perioButton, &QPushButton::clicked, [&] { MainPresenter::get().newPerioPressed(); });
    connect(ui.calendarButton, &QPushButton::clicked, [&] { MainPresenter::get().openCalendar(); });
    connect(ui.statisticButton, &QPushButton::clicked, [&] { MainPresenter::get().statisticPressed(); });
    connect(ui.planButton, &QPushButton::clicked, [&] { MainPresenter::get().newTreatmentPlan(); });
    connect(settingsAction, &QAction::triggered, [&] { MainPresenter::get().userSettingsPressed();});
    connect(ui.pisButton, &QPushButton::clicked, [&] { MainPresenter::get().pisDialog();});
    connect(ui.settingsButton, &QPushButton::clicked, [&] { MainPresenter::get().settingsPressed();});
    connect(ui.invoiceButton, &QPushButton::clicked, [&] { MainPresenter::get().newInvoicePressed(); });
    connect(ui.pdfButton, &QPushButton::clicked, [&] { MainPresenter::get().pdfPressed(); });
    connect(ui.aboutButton, &QPushButton::clicked, this, [&] { AboutDialog d; d.exec(); });
	connect(ui.gameButton, &QPushButton::clicked, this, [&] { openGame(); });
    connect(ui.userButton, &QPushButton::clicked, this, [&] { ui.userButton->showMenu(); });
    connect(ui.mircButton, &QPushButton::clicked, this, [&] { 

        if (!m_chatDialog) return;

        if (!User::isValid()) {
            ModalDialogBuilder::showMessage(
                "За да използвате тази функция въведете коректни данни от Настройки!"
            );

            return;
        }

        setIrcIconAlert(false);
        
        m_chatDialog->openAndConnect();
        
    });

    connect(substituteAction, &QAction::triggered, [&] { MainPresenter::get().substituteAction(); });

    connect(exitAction, &QAction::triggered, [&] { MainPresenter::get().logOut(); });

    connect(ui.notifButton, &QPushButton::clicked, this, [&]{ MainPresenter::get().notificationPressed();});

    ui.userButton->setMenu(userMenu);
    ui.userButton->setIconSize(QSize(25, 25));
    Theme::applyLightShadow(ui.userButton);
    ui.userButton->setIcon(QIcon{":/icons/icon_user.png"});

    SplashScreen::hideAndDestroy();

    ui.tabView->showWelcomeScreen();

    MainPresenter::get().setView(this);

}

TabView* DinoDent::tabView()
{
    return ui.tabView;
}

void DinoDent::setUserLabel(const std::string& doctorName, const std::string& practiceName, bool isSubstitute)
{
    ui.userButton->setText(QString::fromStdString(doctorName));
    //ui.practiceLabel->setText(QString::fromStdString(practiceName));

    userMenu->actions().at(1)->setText(isSubstitute ? "Премахни заместващ ЛДМ" : "Добави заместващ ЛДМ");

    QString title = "DinoDent v";
    title += Version::current().toString().c_str();
    title += " ";
    title += practiceName.c_str();

    auto userPlaceholder = User::doctor().LPK == "000000000";

    ui.mircButton->setHidden(userPlaceholder);
    ui.gameButton->setHidden(userPlaceholder);

    if (doctorName.empty() && m_gameWidget) {
        m_gameWidget->deleteLater();
        m_gameWidget = nullptr;
    }


    setWindowTitle(title);
}

void DinoDent::exitProgram()
{
    QApplication::quit();
}

bool DinoDent::initialized()
{
    return m_loggedIn;
}

void DinoDent::disableButtons(bool printDisabled, bool saveDisabled, bool pdfDisabled)
{
    auto disableFn = [](QPushButton* b, bool disable){
        b->setDisabled(disable);
        disable ? b->setGraphicsEffect(nullptr) : Theme::applyLightShadow(b);
    };

    disableFn(ui.printButton, printDisabled);
    disableFn(ui.saveButton, saveDisabled);
    disableFn(ui.pdfButton, pdfDisabled);
}

void DinoDent::setIrcIconAlert(bool glow)
{
    ui.mircButton->setIconMode(glow ? IconButton::COLOR : IconButton::MONOCHROME);
    ui.mircButton->setAlert(glow ? "!" : "");
}

void DinoDent::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.fillRect(rect(), Theme::mainBackgroundColor);
}

void DinoDent::closeEvent(QCloseEvent* event)
{
    if (!MainPresenter::get().closeAllTabs())
        event->ignore();

    foreach(QWidget * widget, QApplication::topLevelWidgets()) 
    {
        if (widget == this) continue;
        widget->close();
    }
}

void DinoDent::setNotificationIcon(int activeNotifCount)
{
    ui.notifButton->setIconMode(activeNotifCount ? IconButton::COLOR : IconButton::MONOCHROME);
    ui.notifButton->setAlert(activeNotifCount ? std::to_string(activeNotifCount) : "");
    activeNotifCount ? Theme::applyLightShadow(ui.notifButton) : ui.notifButton->setGraphicsEffect(nullptr);

    switch(activeNotifCount){
        case 0: ui.notifButton->setToolTip("Няма активни напомняния"); break;
        case 1: ui.notifButton->setToolTip("1 активно напомняне"); break;
        default: ui.notifButton->setToolTip(QString::number(activeNotifCount) + " активни напомняния");
    }
}

void DinoDent::openIrc()
{
    ui.mircButton->click();
}

void DinoDent::openGame()
{
    if (!m_gameWidget) {

        m_gameWidget = new GameWidget(ui.stackedWidget);
        ui.stackedWidget->addWidget(m_gameWidget);

        connect(m_gameWidget, &GameWidget::exitRequested,
                this, [this] {
            ui.stackedWidget->setCurrentIndex(0);
        });
    }

    ui.stackedWidget->setCurrentWidget(m_gameWidget);
}

DinoDent::~DinoDent()
{
    delete m_gameWidget;
    m_gameWidget = nullptr;

    PixelFont::cleanup();
    AssetLoader::cleanup();

    Theme::cleanUpFusionStyle();
}
