#include "ModalDialogBuilder.h"

#include <QScreen>
#include <QWidget>
#include <QGuiApplication>
#include <QProcess>
#include <QStandardPaths>
#include "View/Widgets/BrowserDialog.h"

void ModalDialogBuilder::openBrowserDialog()
{
    BrowserDialog d;
	d.exec();
}

#include "View/Widgets/SaveDialog.h"

DialogAnswer ModalDialogBuilder::YesNoCancelDailog(const std::string& title)
{
	SaveDialog s(QString::fromStdString(title));
	int answer = s.exec();

	switch (answer)
	{
	case QMessageBox::Yes:
		return DialogAnswer::Yes;
	case QMessageBox::No:
		return DialogAnswer::No;
	default:
		return DialogAnswer::Cancel;
	}
}

#include "View/Widgets/ProcedurePrintSelectDialog.h"

std::optional<std::vector<Procedure>> ModalDialogBuilder::selectProcedures(const std::vector<Procedure>& procedures, FinancingSource source)
{
	std::vector<Procedure> result;

	ProcedurePrintSelectDialog dialog(procedures);

	dialog.selectFinancingSource(source);

	if (dialog.exec() == QDialog::Rejected) {
		return {};
	}

	auto selectedIndexes = dialog.selectedProcedures();

	for (auto idx : selectedIndexes) {
		result.push_back(procedures[idx]);
	}

	return result;
}

#include <QFileDialog>
/*
std::optional<std::string> ModalDialogBuilder::getMonthNotifFromFile()
{
	QString filePath = QFileDialog::getOpenFileName(nullptr, 
		"Изберете месечно известие", "", "XML files(*.xml)");

	if (filePath.isEmpty())
		return {};
	return filePath.toStdString();
}
*/

#include "View/Widgets/BusinessOperationDialog.h"

std::optional<BusinessOperation> ModalDialogBuilder::editBusinessOperation(const BusinessOperation& op)
{
	BuisnessOperationDialog d(op);
	d.exec();
	return d.getResult();
}

std::optional<BusinessOperation> ModalDialogBuilder::addBusinessOperation()
{
	BuisnessOperationDialog d;
	d.exec();

	return d.getResult();
}

#include "View/Widgets/MedicalNoticeDialog.h"
std::optional<MedicalNotice> ModalDialogBuilder::openDialog(const MedicalNotice& notice)
{
	MedicalNoticeDialog d(notice);
	d.exec();
	return d.getResult();
}

#include <QFormLayout>

std::optional<ModalDialogBuilder::BasicProfile> ModalDialogBuilder::basicProfileDialog()
{
	QDialog dlg;
	dlg.setWindowTitle("Първоначална настройка");
	dlg.setModal(true);
	dlg.setStyleSheet("QDialog {background-color: white;}");

	auto* title = new QLabel("Стартирате програмата за първи път. Попълнете Вашите основни данни:", &dlg);

	auto* firstNameEdit = new QLineEdit(&dlg);
	auto* lastNameEdit = new QLineEdit(&dlg);
	auto* practiceEdit = new QLineEdit(&dlg);

	auto* form = new QFormLayout();
	form->addRow("Име:", firstNameEdit);
	form->addRow("Фамилия:", lastNameEdit);
	form->addRow("Име на практика:", practiceEdit);

	auto* cancelBtn = new QPushButton("Отказ", &dlg);
	auto* okBtn = new QPushButton("OK", &dlg);
	okBtn->setDefault(true);
	okBtn->setEnabled(false);

	QObject::connect(cancelBtn, &QPushButton::clicked, &dlg, &QDialog::reject);
	QObject::connect(okBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

	auto updateOkEnabled = [&]() {
		const bool ok =
			!firstNameEdit->text().trimmed().isEmpty() &&
			!lastNameEdit->text().trimmed().isEmpty() &&
			!practiceEdit->text().trimmed().isEmpty();
		okBtn->setEnabled(ok);
		};

	QObject::connect(firstNameEdit, &QLineEdit::textChanged, &dlg, [&](const QString&) { updateOkEnabled(); });
	QObject::connect(lastNameEdit, &QLineEdit::textChanged, &dlg, [&](const QString&) { updateOkEnabled(); });
	QObject::connect(practiceEdit, &QLineEdit::textChanged, &dlg, [&](const QString&) { updateOkEnabled(); });

	auto* buttons = new QHBoxLayout();
	buttons->addStretch(1);
	buttons->addWidget(cancelBtn);
	buttons->addWidget(okBtn);

	auto* root = new QVBoxLayout(&dlg);
	root->addWidget(title);
	root->addLayout(form);
	root->addLayout(buttons);

	dlg.resize(460, dlg.sizeHint().height());

	if (dlg.exec() != QDialog::Accepted)
		return std::nullopt;

	BasicProfile p;
	p.firstName = firstNameEdit->text().trimmed().toStdString();
	p.lastName = lastNameEdit->text().trimmed().toStdString();
	p.practiceName = practiceEdit->text().trimmed().toStdString();

	if (p.firstName.empty() || p.lastName.empty() || p.practiceName.empty())
		return std::nullopt;

	return p;
}

#include "View/SubWidgets/SnapshotViewer.h"
void ModalDialogBuilder::showSnapshots(const std::vector<HisSnapshot>& snapshots)
{
	QDialog d;
	d.setWindowTitle("Резултат от лечение");
	QVBoxLayout* mainLayout = new QVBoxLayout(&d);
	mainLayout->setContentsMargins(0, 0, 0, 0);
	d.setLayout(mainLayout);
	SnapshotViewer* v = new SnapshotViewer(&d);
	mainLayout->addWidget(v);
	v->setSnapshots(snapshots);
	d.exec();
}

bool ModalDialogBuilder::askDialog(const std::string& questionText, bool defaultAnswer)
{
	QMessageBox msg;

	msg.setWindowTitle("DinoDent");

	msg.setText(QString::fromStdString(questionText));
	msg.setStandardButtons(QMessageBox::Yes | QMessageBox::No );
	msg.setButtonText(QMessageBox::Yes, "Да");
	msg.setButtonText(QMessageBox::No, "Не");

	if(!defaultAnswer)
	{
		msg.setDefaultButton(QMessageBox::No);
	}

	msg.setIcon(QMessageBox::Question);

	return msg.exec() == QMessageBox::Yes;
}

void ModalDialogBuilder::showError(const std::string& error)
{

	QMessageBox msgBox;
	msgBox.setIcon(QMessageBox::Critical);
	msgBox.setWindowTitle("Възникна грешка");
	msgBox.setText(QString::fromStdString(error));
	msgBox.setStandardButtons(QMessageBox::Ok);
	msgBox.exec();

}

#include "View/Widgets/MultilineDialog.h"

void ModalDialogBuilder::showMultilineDialog(const std::string& text, const std::string& title)
{
	MultilineDialog d(text);

	d.setWindowTitle(title.c_str());
	d.exec();
}

void ModalDialogBuilder::showMessage(const std::string& message)
{
	QMessageBox msgBox;
	msgBox.setModal(true);
	msgBox.setText(QString::fromStdString(message));
	msgBox.exec();
}

#include "View/Widgets/SettingsDialog.h"

void ModalDialogBuilder::openSettingsDialog(int settingsTab)
{
	SettingsDialog d;
	d.focusTab(static_cast<SettingsDialog::Tab>(settingsTab));
	d.exec();
}

#include "View/Widgets/ButtonDialog.h"

int ModalDialogBuilder::openButtonDialog(const std::vector<std::string>& buttonNames, const std::string& title, const std::string& description)
{
	ButtonDialog d(buttonNames, title, description);

	d.exec();

	return d.getResult();
}
/*
std::optional<std::string> ModalDialogBuilder::getFileNamePath(const std::string& filename)
{	
	QString dirPath = QFileDialog::getSaveFileName(nullptr, "Запазване на финансовия документ",
		QString::fromStdString(filename),
		"XML (*xml)");
		
	if (dirPath.isEmpty())
		return {};

	return dirPath.toStdString();


}
*/
void ModalDialogBuilder::saveFile(const std::string& data, const std::string& filename)
{
	QString desktopPath = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
	QString defaultFilePath = QDir(desktopPath).filePath(filename.c_str());

	QString dirPath = QFileDialog::getSaveFileName(nullptr, "Запазване на финансовия документ",
		defaultFilePath,
		"XML (*xml)");
		
	if (dirPath.isEmpty()) return;

	QFile file(dirPath);

	//Open the file
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;

	QTextStream out(&file);

	out << data.c_str();

	file.close();

	openExplorer(dirPath.toStdString());
}

std::optional<std::string> ModalDialogBuilder::openFile()
{
	QString filePath = QFileDialog::getOpenFileName(nullptr,
		"Изберете месечно известие", "", "XML files(*.xml)");

	if (filePath.isEmpty())
		return {};

	QFile file(filePath);

	//Open the file
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};

	QString result = file.readAll();

	file.close();

	return result.toStdString();
}

std::vector<std::string> ModalDialogBuilder::openFiles()
{

	QStringList pathList = QFileDialog::getOpenFileNames(nullptr,
		"Изберете XML файлове", "", "XML files(*.xml)");

	if (pathList.isEmpty())
		return {};

	std::vector<std::string> result;

	for (auto& filePath : pathList)
	{
		QFile file(filePath);
		//Open the file
		if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) continue;

		QString contents = file.readAll();

		file.close();

		result.push_back(contents.toStdString());
	}

	return result;
}

std::optional<std::string> ModalDialogBuilder::getFilePath(const std::string& filename)
{
	QString dirPath = QFileDialog::getSaveFileName(nullptr, "Запазване на фискалния опис",
		QString::fromStdString(filename),
		"PDF (*pdf)");

	if (dirPath.isEmpty()) return{};

	return dirPath.toStdString();
}

#include "View/Widgets/ErrorDetailedDialog.h"

void ModalDialogBuilder::showDetailedError(const std::string& descr, const std::string& details)
{
	ErrorDetailedDialog d(descr, details);
	d.exec();
}

#include "View/Widgets/AllergyDialog.h"

std::optional<Allergy> ModalDialogBuilder::openAllergyDialog(const Allergy& a)
{
	AllergyDialog d(a);
	d.exec();

	return d.getResult();
}

#include "View/Widgets/ICD10Dialog.h"

ICD10 ModalDialogBuilder::icdDialog(const ICD10& icd)
{
	ICD10Dialog d(icd);
	d.exec();
	return d.getResult();
}

void ModalDialogBuilder::openExplorer(const std::string& path)
{
	#ifdef _WIN32    //Code for Windows
		QProcess::startDetached("explorer.exe", { "/select,", QDir::toNativeSeparators(path.c_str()) });
	#elif defined(__APPLE__)    //Code for Mac
        QString pathstr = "tell application \"Finder\" to reveal POSIX file \"";
        pathstr += path;
        pathstr += "\"" ;
        QProcess::execute("/usr/bin/osascript", { "-e", pathstr });
		QProcess::execute("/usr/bin/osascript", { "-e", "tell application \"Finder\" to activate" });
    #endif
        Q_UNUSED(path)
        return;
}

#include <QInputDialog>

std::optional<std::string> ModalDialogBuilder::getStringInput(const std::string& dialogName, const std::string& fieldName, const std::string& inputText)
{
	bool ok;

    QString text = QInputDialog::getText(nullptr, dialogName.data(),
        fieldName.data(),
        QLineEdit::Normal, inputText.data(), &ok);

    if (!ok) return {};

    return text.toStdString();
}

#include "View/Widgets/PinPromptDialog.h"

std::string ModalDialogBuilder::pinPromptDialog(const std::string& pem, const std::string& driver)
{
	PinPromptDialog d(pem, driver);
	d.exec();

	return d.getResult().toStdString();
}

#include "View/Widgets/PisDialog.h"

void ModalDialogBuilder::pisDialog(MonthNotifPresenter* presenter)
{
	PisDialog d;
	d.monthNotifView()->setPresenter(presenter);
	d.exec();
}
#include "View/uiComponents/PixmapLabel.h"

void ModalDialogBuilder::displayPixmap(const QPixmap& px)
{
	QDialog dlg;
	dlg.setWindowTitle("Преглед на подпис");

	dlg.setAutoFillBackground(true);
	QPalette pal = dlg.palette();
	pal.setColor(QPalette::Window, Qt::white);
	dlg.setPalette(pal);

	auto pic = new QLabel(&dlg);
	pic->setPixmap(px);
	pic->setMinimumHeight(px.height() + 24);
	pic->setMinimumWidth(px.width() + 24);
	pic->setScaledContents(true);
	pic->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
	pic->setAlignment(Qt::AlignCenter);

	auto footer = new QLabel("Изображението е илюстративно.\n"
		"Истинският подпис е изпратен към НЗИС\n"
		"под формата на Base64 кодиран хеш.",
		&dlg);
	footer->setWordWrap(true);
	footer->setAlignment(Qt::AlignCenter);
	footer->setStyleSheet("color:#555;");


	auto layout = new QVBoxLayout(&dlg);
	layout->addWidget(pic, 1);
	layout->addWidget(footer, 0);
	layout->setContentsMargins(12, 12, 12, 12);
	layout->setSpacing(8);

	dlg.exec();
}

#include "View/Widgets/InputDialog.h"

std::string ModalDialogBuilder::inputDialog(
    const std::string& label,
	const std::string& title, 
	const std::string& input, 
	bool asPassword, 
	bool emptyNotAllowed
)
{
	InputDialog d(asPassword);
    d.setLabel(label);
	d.setTitle(title);
	d.setInput(input);
	d.enableNotEmptyValidator(emptyNotAllowed);
	d.exec();
	return d.result();
}




std::optional<std::pair<Date, Date> > ModalDialogBuilder::selectPeriod()
{
    QDialog dialog;
    dialog.setWindowTitle("Изберете период");

    QFormLayout layout(&dialog);

    QDateEdit from(QDate::currentDate());
    QDateEdit to(QDate::currentDate());

    for (auto* edit : { &from, &to })
    {
        edit->setDisplayFormat("dd.MM.yyyy 'г.'");
        edit->setCalendarPopup(true);
        edit->setLocale(QLocale(QLocale::Bulgarian));
    }

    layout.addRow("От:", &from);
    layout.addRow("До:", &to);

    to.setMinimumDate(from.date());

    QObject::connect(&from, &QDateEdit::dateChanged,
                     &to, &QDateEdit::setMinimumDate);

    QDialogButtonBox buttons(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel
        );

    QObject::connect(&buttons, &QDialogButtonBox::accepted,
                     &dialog, &QDialog::accept);

    QObject::connect(&buttons, &QDialogButtonBox::rejected,
                     &dialog, &QDialog::reject);

    layout.addRow(&buttons);

    if (dialog.exec() != QDialog::Accepted)
        return std::nullopt;

    const auto toDate = [](const QDate& d) {
        return Date(d.day(), d.month(), d.year());
    };

    return std::make_pair(toDate(from.date()), toDate(to.date()));
}
