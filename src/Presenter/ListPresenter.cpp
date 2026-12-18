#include "ListPresenter.h"

#include "Database/DbDoctor.h"
#include "GlobalSettings.h"
#include "Database/DbPractice.h"
#include "Database/DbReferral.h"
#include "Database/DbAmbList.h"
#include "Database/DbProcedure.h"
#include "Database/DbPatient.h"
#include "Database/DbMedicalNotice.h"
#include "Database/DbSickLeave.h"
#include "Database/DbTreatmentPlan.h"

#include "Model/User.h"
#include "Model/Validators/AmbListValidator.h"
#include "Model/FreeFunctions.h"

#include "Presenter/ProcedureDialogPresenter.h"
#include "Presenter/ProcedureEditorPresenter.h"
#include "Presenter/ReferralPresenter.h"
#include "Presenter/TabPresenter.h"
#include "Presenter/PatientHistoryPresenter.h"
#include "Presenter/DetailedStatusPresenter.h"
#include "Presenter/FiscalReceiptPresenter.h"

#include "View/Graphics/PaintHint.h"
#include "View/ModalDialogBuilder.h"
#include "View/Widgets/ProcedurePrintSelectDialog.h"
#include "View/Widgets/SignatureViewDialog.h"
#include "View/Widgets/ListView.h"
#include "View/Widgets/TabView.h"
#include "View/Widgets/DeclarationTemplateDialog.h"
#include "View/Widgets/SickLeaveDialog.h"

#include "Printer/Print.h"
#include "Printer/FilePaths.h"

ListPresenter::ListPresenter(TabView* tabView, std::shared_ptr<Patient> patient, long long rowId)
    :
    TabInstance(tabView, TabType::AmbList, patient),
    patient_info(tabView->listView()->tileInfo(), patient),
    view(tabView->listView()),
    m_amblist(rowId ? DbAmbList::getListData(rowId) : DbAmbList::getNewAmbSheet(patient->rowid))
{
    patient_info.setParent(this);

    surf_presenter.setStatusControl(this);

    if (m_amblist.rowid) {
        if (m_amblist.treatment_end.empty()) {
            m_amblist.treatment_end = m_amblist.date;
        }
        return;
    }

    //the list is NEW:

    m_amblist.treatment_end = FreeFn::getTimeStampLocal();

    if(User::substitute()){
        m_amblist.substitute_lpk = User::substitute()->LPK;
    }

    m_amblist.nhifData.isUnfavourable =
        User::practice().isUnfavourable() &&
        patient->city.isUnfav();

    m_amblist.lrn = FreeFn::getUuid();
    
}

void ListPresenter::statusChanged()
{
    m_checkModel = CheckModel(m_amblist.teeth.getSelectedTeethPtr(m_selectedIndexes));
    m_dsnCheckModel = CheckModel(m_amblist.teeth.getSelectedDsnPtr(m_selectedIndexes));

    view->setCheckModel(m_checkModel, m_dsnCheckModel);

    for (auto& idx : m_selectedIndexes)
    {
        view->repaintTooth(
            ToothPaintHint(m_amblist.teeth[idx], patient->teethNotes[idx])
        );
    }

    if (m_selectedIndexes.size() == 1)
        surf_presenter.setTooth(m_amblist.teeth[m_selectedIndexes[0]], patient->teethNotes[m_selectedIndexes[0]].size());

    makeEdited();
}

void ListPresenter::setHisButtonToView()
{
    if (m_amblist.nrn.empty()) {
        
        view->setHisButtonText(
            ListView::HisButtonProperties
            {
                .hideSpinBox = false,
                .buttonText = "Изпрати към НЗИС",
                .hoverText = "Изпрати към НЗИС"
            }
        );

        return;
    }

    if (m_amblist.nrn.size())
    {
        ListView::HisButtonProperties prop
        {
            .hideSpinBox = true,
            .buttonText = m_amblist.his_updated ? m_amblist.nrn : "Изпрати за корекция",
            .hoverText = m_amblist.his_updated ? "Анулирай" : "Изпрати за корекция"
        };

        view->setHisButtonText(prop);

        return;
    }
}

void ListPresenter::makeEditedOnTimeChange(bool treatmentEndChanged)
{
    m_amblist.signature_bitmap = {};
    m_amblist.signature_data.clear();
    view->setSignature({});

    if (m_amblist.nrn.size()) {
        m_amblist.his_updated = false;

        if (isCurrent()) {
            setHisButtonToView();
        }

    }

    auto monthlySheets = User::practice().generateMonthlySheets();

    auto startDate = Date(m_amblist.date);
	auto endDate = Date(m_amblist.treatment_end);

    if (!treatmentEndChanged) //a.k.a. ambDate changed
    {
		endDate.month = startDate.month;
		endDate.year = startDate.year;

        if(!monthlySheets || endDate.day < startDate.day) {
            endDate.day = startDate.day;
		}

		m_amblist.treatment_end = endDate.to8601() + m_amblist.treatment_end.substr(10);
        
        if(m_amblist.treatment_end < m_amblist.date) {
            m_amblist.treatment_end = m_amblist.date;
		}

		view->setTreatmentEnd(m_amblist.treatment_end);
    }
    else {
		
		startDate.month = endDate.month;
        startDate.year = endDate.year;

        if (!monthlySheets || startDate.day > endDate.day) {
            startDate.day = endDate.day;
        }

		m_amblist.date = startDate.to8601() + m_amblist.date.substr(10);
    
        if (m_amblist.date > m_amblist.treatment_end) {
            m_amblist.date = m_amblist.treatment_end;
        }

		view->setDateTime(m_amblist.date);
    }
    
    for(auto& p : m_amblist.procedures) {
			
		p.date.month = startDate.month;
		p.date.year = startDate.year;

        if (!monthlySheets || p.date.day < startDate.day) { p.date.day = startDate.day; }

        if (p.date.day > endDate.day) { p.date.day = endDate.day; }
        
	}

    view->setProcedures(m_amblist.procedures.list());
    
	TabInstance::makeEdited();
}

void ListPresenter::makeEdited()
{
	//if you change implementation, change also in ListPresenter::makeEditedOnTimeChange()

    m_amblist.signature_bitmap = {};
    m_amblist.signature_data.clear();
    view->setSignature({});

    if (m_amblist.nrn.size()) {
        m_amblist.his_updated = false;

        if (isCurrent()) {
            setHisButtonToView();
        }

    }

	//treatment end update

    auto newTreatmentEnd = FreeFn::getTimeStampLocal();

	//daily sheets edited from another day
    if (!User::practice().generateMonthlySheets()) {
        if (Date(newTreatmentEnd) != Date(m_amblist.date))
        {
            TabInstance::makeEdited(); 
            return;
        }
    }

    //or monthly sheets edited from another month
    if (User::practice().generateMonthlySheets()){
        if(!Date(newTreatmentEnd).isTheSameMonthAs(m_amblist.date))
        {
            TabInstance::makeEdited();
            return;
        }

    }

    if (m_amblist.procedures.size()) {

        if (Date(newTreatmentEnd) < (m_amblist.procedures.end() - 1)->date)
        {
            newTreatmentEnd = (m_amblist.procedures.end() - 1)->date.to8601() + m_amblist.treatment_end.substr(10);
        }
    }
    else {

        if (Date(newTreatmentEnd) < m_amblist.getDate())
        {
            newTreatmentEnd = m_amblist.date;
		}
    }

    if (newTreatmentEnd > m_amblist.treatment_end) {
		m_amblist.treatment_end = newTreatmentEnd;
        view->setTreatmentEnd(m_amblist.treatment_end);
    }

    TabInstance::makeEdited();
}

void ListPresenter::printPrv(bool toPdf)
{

    if (toPdf && m_amblist.nrn.empty()) {
        ModalDialogBuilder::showMessage("Първо изпратете амбулаторния лист към НЗИС");
        return;
    }

    std::vector<Procedure> selectedProcedures;
    bool printNhif = false;

    if (m_amblist.procedures.size() || m_amblist.referrals.size())
    {
        ProcedurePrintSelectDialog dialog(m_amblist.procedures.list(), true);

        for (auto& p : m_amblist.procedures) {

            if (p.isNhif()) {
                dialog.selectFinancingSource(FinancingSource::NHIF);
                break;
            }
        }

        if (dialog.exec() == QDialog::Rejected) {
            return;
        }

        auto selectedIndexes = dialog.selectedProcedures();

        for (auto idx : selectedIndexes) {
            selectedProcedures.push_back(m_amblist.procedures.at(idx));
        }

        printNhif = dialog.printNhifAmbSheet();

    }

    bool nhifProceduresOnly =
        std::find_if(selectedProcedures.begin(), selectedProcedures.end(),
            [&](const Procedure& p) { return p.financingSource != FinancingSource::NHIF; }
        ) == selectedProcedures.end();

    if (printNhif && selectedProcedures.size() > 6) {
        printNhif = !ModalDialogBuilder::askDialog(
            "Избрали сте повече от 6 процедури. "
            "Желаете ли да бъде принтиран амбулаторен лист с повече позиции за процедурите? "
        );
    }

    std::string filepath;

    //get dir
    if (toPdf) {
        filepath = FilePaths::get(m_amblist, *patient, printNhif);
        if (filepath.empty()) return;
    }


    bool success = Print::ambList(m_amblist, *patient, printNhif, selectedProcedures, filepath);

    if (!toPdf) return;

    if (!User::signatureTablet().isPDFconfigured()) {
        
        if (ModalDialogBuilder::askDialog(
            "Файлът е запазен успешно. Желаете ли да отворите директорията?"
        ))
        {
            ModalDialogBuilder::openExplorer(filepath);   
        }

        return;
    }

    if (ModalDialogBuilder::askDialog("Файлът е запазен успешно. Желаете ли да го подпишете с графологичен таблет?")){
        
        User::signatureTablet().signPdf(filepath);
        
        return;
	}

}

void ListPresenter::fetchListProcedures(const std::string& nrn)
{
    eDentalFetchService.sendRequest(nrn,
        [&](const AmbList& result, const Patient& patient) {

			m_amblist.procedures = result.procedures;
			m_amblist.nrn = result.nrn;
			m_amblist.lrn = result.lrn;
			m_amblist.date = result.date;
			m_amblist.treatment_end = result.treatment_end;
			m_amblist.basedOn = result.basedOn;
			m_amblist.teeth = result.teeth;
			m_amblist.his_updated = true;

			DbAmbList::update(m_amblist);

			edited = false;

            refreshTabName();

            if (isCurrent())
            {
				setDataToView();
            }

            ModalDialogBuilder::showMessage("Амбулаторният лист е синхронизиран с НЗИС успешно");
        }
	);
}


void ListPresenter::setDataToView()
{
    view->setPresenter(this);

    patient_info.setDate(m_amblist.getDate());

    patient_info.setCurrent(true);

    setHisButtonToView();

    view->setDateTime(m_amblist.date);
    view->setTreatmentEnd(m_amblist.treatment_end);
    view->showAddPlannedButton(DbTreatmentPlan::getActiveTreatmentPlan(patient->rowid));
    view->setSignature(m_amblist.signature_bitmap);

    surf_presenter.setStatusControl(this);
    surf_presenter.setView(view->surfacePanel());
    view->surfacePanel()->setPresenter(&surf_presenter);

    for (int i = 0; i < 32; i++)
    {
        view->repaintTooth(ToothPaintHint(m_amblist.teeth[i], patient->teethNotes[i]));
    }

    view->setNotes(patient->teethNotes);

    view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);

    refreshProcedureView();
    dynamicNhifConversion();

    view->focusTeethView(m_selectedIndexes.size());

    view->setSelectedTeeth(m_selectedIndexes);

    if (!firstFocus){ return; }

    bool hasNhifContract = User::hasNhifContract();

    std::vector<std::pair<BulkRequester::RequestType, bool>> requestTypes =
        {
            { BulkRequester::NhifProcedures, hasNhifContract && User::settings().getPisHistoryAuto },
            { BulkRequester::Hospitalizations, User::settings().getHospitalizationAuto },
            { BulkRequester::NhifMedicalConditions, hasNhifContract && User::settings().getClinicalConditionsAuto && isNew() },
            { BulkRequester::HISDentalHistory, User::settings().getHisHistoryAuto || (hasNhifContract && User::settings().getPisHistoryAuto)},
            { BulkRequester::HISMedicalConditions, User::settings().getClinicalConditionsAuto && isNew() },
            { BulkRequester::Allergies, User::settings().getAllergiesAuto && isNew() }
        };

    std::vector<BulkRequester::RequestType> requests;
    requests.reserve(requestTypes.size());

    for (auto& [type, enabled] : requestTypes)
    {
        if (enabled) {
            requests.push_back(type);
        }
    }

    bulkRequester.setCallback([&](const BulkRequester::Result& result) {handleBulkRequestResult(result); });

    bulkRequester.sendRequest(*patient, requests);

    firstFocus = false;
}


void ListPresenter::handleBulkRequestResult(const BulkRequester::Result& result)
{
    if (result.hospitalizations.size())
    {
        for (auto& h : result.hospitalizations)
        {
            if (h.status == Hospitalization::Status::Active)
            {
                ModalDialogBuilder::showMessage(
                    "Открита е активна хоспитализация с начална дата " +
                    Date(h.authoredOn).toBgStandard(true)
                );

                break;
            }
        }
    }

    if (result.allergies.size())
    {
        patient->allergies = result.allergies;

        DbPatient::updateAllergies(patient->rowid, patient->allergies);
    }

    if (result.pastDiseases.size())
    {
        for (const auto& condition : result.pastDiseases) {
            bool exists = false;

            for (const auto& existing : patient->medStats.history) {
                if (existing.diagnosis == existing.diagnosis) {
                    exists = true;
                    break;
                }
            }

            if (!exists) {
                patient->medStats.history.push_back(condition);
            }
        }

        DbPatient::updateMedStatus(patient->rowid, patient->medStats);
    }

    if (result.currentDiseases.size())
    {
        for (const auto& current : result.currentDiseases) {
            bool exists = false;

            for (const auto& existing : patient->medStats.condition) {
                if (current.diagnosis == existing.diagnosis) {
                    exists = true;
                    break;
                }
            }

            if (!exists) {
                patient->medStats.condition.push_back(current);
            }
        }

        DbPatient::updateMedStatus(patient->rowid, patient->medStats);
    }

    if (result.pisDentalActivities.has_value())
    {
        patient->PISHistory = result.pisDentalActivities.value();
    }

    if (result.hisDentalRecords.has_value())
    {
        patient->HISHistory = result.hisDentalRecords.value();
    }

    if (result.hisSnapshots.size() && m_amblist.isNew() && User::settings().getHisHistoryAuto)
    {
        auto& lastHisSnapshotDate = result.hisSnapshots.back().date;

        auto lastDbProcedureDate = DbProcedure::getLastVisitDate(patient->rowid);

        if (m_amblist.teeth.noData() || (
            lastHisSnapshotDate > lastDbProcedureDate
            && ModalDialogBuilder::askDialog(
                "В НЗИС е открит по-актуален орален статус. Желаете ли да го заредите?"
            )
            )
            ) {
            m_amblist.teeth.copyFromHis(result.hisSnapshots.back().teeth);
        }

        if (isCurrent()) {

            for (int i = 0; i < 32; i++)
            {
                view->repaintTooth(ToothPaintHint{ m_amblist.teeth[i], patient->teethNotes[i] });
            }
        }
    }

    if (isCurrent()) {
        patient_info.refreshPatientData();
        calculateNhifPackage();
    }
}

void ListPresenter::setTreatmentAsCompleted()
{
    auto activePlanRowid = DbTreatmentPlan::getActiveTreatmentPlan(patient->rowid);

    if(!activePlanRowid) return;

    if(!ModalDialogBuilder::askDialog("Всички процедури в текущия лечебен план са извършени. Желаете ли да го маркирате като изпълнен?")) return;

    //check if already opened:
    auto tabIdx = TabPresenter::get().documentTabOpened(TabType::TreatmentPlan, activePlanRowid);

    if(tabIdx != -1){
        RowInstance tab(TabType::TreatmentPlan);
        tab.rowID = activePlanRowid;
        tab.patientRowId = patient->rowid;

        TabPresenter::get().open(tab, true);
        return;
    }

    DbTreatmentPlan::setAsCompleted(activePlanRowid);
    view->showAddPlannedButton(DbTreatmentPlan::getActiveTreatmentPlan(patient->rowid));
}

void ListPresenter::dynamicNhifConversion()
{

    auto substitute = DbDoctor::getDoctor(m_amblist.substitute_lpk);

    if (User::hasNhifContract()) {

        view->setNhifData(
            m_amblist.nhifData, 
            User::practice().isUnfavourable(), 
            User::practice().nhif_contract->nssi_pass.size(),
            substitute.has_value() ? "<b>" + substitute->getFullName(true) + "</b> (заместващ ЛДМ)" : ""
        );
    }
    else
    {
        view->hideNhifSheetData();
    }

}

void ListPresenter::patientDataChanged()
{
    if (!User::practice().isUnfavourable()) { return; }
        
    if (patient->city.isUnfav() == m_amblist.nhifData.isUnfavourable) { return; }
    
    m_amblist.nhifData.isUnfavourable = !m_amblist.nhifData.isUnfavourable;

    //marking the list as edited only if the unfavourable condition has been changed
    dynamicNhifConversion();
    makeEdited();
}

void ListPresenter::calculateNhifPackage()
{
	auto currentDate = Date::currentDate(); 

    if (!User::hasNhifContract() ||
        m_amblist.getDate().isFromPreviousMonths(currentDate) ||
		!patient->insuranceStatus ||
        patient->insuranceStatus->status == Insured::NoData ||
        !patient->PISHistory ||
        !patient->HISHistory
        ) {

        view->setNhifPackage(0, 0, 0, 0, 0, 0);
        return;
    }

    auto nhifProcedures = *patient->PISHistory;

    if (patient->HISHistory) {
        for (auto& p : *patient->HISHistory) {
            if (p.isNhif() &&
                p.date.month == currentDate.month &&
                p.date.year == currentDate.year &&
                p.nrn != m_amblist.nrn
                )
            {
                nhifProcedures.push_back(p);
            }
        }
    }

    if (currentDate.day < 5) //last month report has to be sent by the 3rd workday of the month
    { 
        std::vector<Procedure> lastMonthProceduresNhif;

        for (auto& p : nhifProcedures) {
            if (p.date.isFromLastMonth(currentDate)) {
                lastMonthProceduresNhif.push_back(p);
            }
        }

        std::vector<Procedure> lastMonthProceduresOtherDb; 

        //usiong either HIS history or local database
        for (auto& p : patient->HISHistory ? 
            *patient->HISHistory 
            : 
            DbProcedure::getPatientProcedures(patient->rowid))
        {
                if (p.date.isFromLastMonth(currentDate) && p.isNhif()) {
                    lastMonthProceduresOtherDb.push_back(p);
                }
        }
            
        //it means the report hasn't been sent to NHIF yet, so we need to add the procedures from the database
        if (lastMonthProceduresOtherDb.size() > lastMonthProceduresNhif.size()) {
            for (auto& p : lastMonthProceduresOtherDb) {
                nhifProcedures.push_back(p);
            }
        }
    }

    //getting procedures from the current ambulatory sheet

    for (auto& p : m_amblist.procedures) {
        if (p.isNhif()) {
            nhifProcedures.push_back(p);
        }
    }
    
        
    int exam = 0;
    int maxProcedures = 0;
    int performedProcedures = 0;
    bool upperDenture = false;
    bool lowerDenture = false;

    maxProcedures = 4;
    
    if(patient->isAdult(m_amblist.getDate()) && m_amblist.getDate() < Date(1,11,2026)){
        maxProcedures = 3;
	}

    static const std::set<int> packageCodes{ 301, 332, 333, 508, 509 };

    static const std::set<int> dentureCodes{ 832, 833 };

    for (auto& p : nhifProcedures) {

        auto nhifCode = p.code.nhifCode();

        if (dentureCodes.contains(nhifCode)) {

            auto dueDate = Date(p.date);

            dueDate.year += 4;

            if (dueDate < currentDate) continue;

            if (nhifCode == 832) { upperDenture = true; }
            if (nhifCode == 833) { lowerDenture = true; }

            continue;
        }

        if (p.date.year != currentDate.year) continue;

        if (p.code.nhifCode() == 101) {
            exam ++;
            continue;
        }

        if (packageCodes.contains(nhifCode)) {
            performedProcedures++;
        }

    }

    if (patient->insuranceStatus->status == Insured::No &&
        !exam && !performedProcedures && !upperDenture && !lowerDenture) {
		view->setNhifPackage(0, 0, 0, 0, 0, 0);
        return;
    }

    view->setNhifPackage(
        exam,
        maxProcedures,
        performedProcedures,
        upperDenture,
        lowerDenture,
        patient->insuranceStatus->status == Insured::Yes
	);
}

void ListPresenter::setSignature(const std::vector<unsigned char> sig_bitmap, const std::string sig_data)
{
    m_amblist.signature_bitmap = sig_bitmap;
    m_amblist.signature_data = sig_data;

    DbAmbList::update(m_amblist);

    refreshTabName();

    if(!isCurrent()){ return; }

    view->setSignature(sig_bitmap);

}

bool ListPresenter::isValid()
{
    bool nonExamProcedureFound = false;

    for (auto& p : m_amblist.procedures)
    {

        switch (p.code.type()) {

            case ProcedureType::FullExam:

                if (nonExamProcedureFound) {

                    bool answer = ModalDialogBuilder::askDialog(
                        "С оглед на правилната хронология на пациентското досие в НЗИС, "
                        "процедурата тип преглед/дентален статус трябва да бъде винаги първа по ред. "
                        "Желаете ли да я преместя автоматично?"
                    );

                    if(answer) {
                        putExamFirst();
                        refreshProcedureView();
                        break;
					}

                    return false;
                }

                break;

            case ProcedureType::General:
            case ProcedureType::ToothNonSpecific:
                continue;

            default: nonExamProcedureFound = true;
        }

    }


    for (auto& p : m_amblist.procedures)
    {
        auto& idx = p.getToothIndex();

        if (idx.supernumeral && !m_amblist.teeth[idx.index][Dental::HasSupernumeral])
        {
            ModalDialogBuilder::showError(
            "За да запишете процерура на свръхброен зъб, отбележете го като такъв в статуса!"
            );
            return false;
        }

        if (p.code.getScope() == ProcedureScope::SingleTooth
            && m_amblist.teeth.at(p.getToothIndex()).noData())
        {

            std::string errMsg = "За процедура ";
            errMsg += p.code.code();
            errMsg += " въвеждането на статус на зъб ";
            errMsg += idx.getNhifNumenclature();
            errMsg += " е задължително";

            ModalDialogBuilder::showError(errMsg);
            return false;
        }
    }

    auto date = m_amblist.getDate();

    for (auto& p : m_amblist.procedures)
    {
        if (p.date < date) {
            ModalDialogBuilder::showError("Датата на процедурите не трябва да е по-малка от тази на амбулаторния лист");
            return false;
        }

        if (p.date.month != date.month || p.date.year != date.year)
        {
            ModalDialogBuilder::showError("Датата на процедурите и тази на амбулаторния лист трябва да са от един и същи месец!");
            return false;
        }

    }

    if (m_amblist.isNhifSheet() && 
        !patient->PISHistory.has_value() &&
        !patient->HISHistory.has_value()
        ) 
    {
        ModalDialogBuilder::showMessage(
            "Не са заредени данни от ПИС и НЗИС. "
            "Листът ще бъде валидиран само "
            "спрямо съществуващите записи в локалната база данни");
    }


    AmbListValidator checker(m_amblist, *patient);

    if (!checker.ambListIsValid() &&
        !ModalDialogBuilder::askDialog(checker.getErrorMsg() + "\nЖелаете ли да запазите листа въпреки това?")) {
        return false;
    }
    
    if (checker.exceededMonthlyLimit() && 
        !ModalDialogBuilder::askDialog(checker.getErrorMsg() + "\nЖелаете ли да запазите листа въпреки това?")) {
        return false;
	}

    return true;

}

void ListPresenter::putExamFirst()
{
	if (m_amblist.procedures.size() < 2) return;

	auto date = m_amblist.procedures[0].date;

    for (size_t i = 1; i < m_amblist.procedures.size(); i++)
    {
        if (m_amblist.procedures[i].code.type() == ProcedureType::FullExam)
        {
			m_amblist.procedures[i].date = date;
        }
	}

    std::stable_partition(
        m_amblist.procedures.begin(),
        m_amblist.procedures.end(),
        [](const auto& p) { return p.code.type() == ProcedureType::FullExam; }
    );
}

void ListPresenter::syncAmbDate(const Date& procedureDate)
{
	//ensure that all procedures are in the same month
    for(auto& p : m_amblist.procedures) {
        p.date.month = procedureDate.month;
        p.date.year = procedureDate.year;
	}
	
    auto startDate = Date(m_amblist.date);
	auto endDate = Date(m_amblist.treatment_end);

    //treatment start logic
	startDate.month = procedureDate.month;
	startDate.year = procedureDate.year;

    if(startDate.day > procedureDate.day){ startDate.day = procedureDate.day; }

	m_amblist.date = startDate.to8601() + m_amblist.date.substr(10);

	view->setDateTime(m_amblist.date); //update view
    
    //reatment end logic

	endDate.month = procedureDate.month;
	endDate.year = procedureDate.year;

	if (endDate < procedureDate){ endDate.day = procedureDate.day; }

     m_amblist.treatment_end = endDate.to8601() + m_amblist.treatment_end.substr(10);
     view->setTreatmentEnd(m_amblist.treatment_end);
}


TabName ListPresenter::getTabName()
{
    TabName n;

    if (m_amblist.isNew()) {
        n.header += "Нов амб. лист ";
    }
    else if (m_amblist.nrn.size()) {
        n.header += "Амб. лист ";
        n.header += m_amblist.nrn;
    }
    else if (m_amblist.number){
        n.header += "Амб. лист №";
        n.header += std::to_string(m_amblist.number);
    }
    else {
        n.header += "Амбулаторен лист ";
    }

    n.footer = patient->FirstName;
    n.footer += " ";
    n.footer += patient->LastName;

    n.indicatorColor = patient->colorNameRgb;

    if (m_amblist.isNhifSheet()) {
        n.footer_icon = CommonIcon::NHIF;
    }

    if (m_amblist.nrn.empty() && m_amblist.signature_bitmap.size()) {
        n.header_icon = CommonIcon::SIGNATURE;
    }

    if (m_amblist.nrn.size()) {
        n.header_icon = m_amblist.signature_bitmap.size() ? CommonIcon::SIGNATURE : CommonIcon::HIS;

        if (!m_amblist.his_updated) {
            n.header_icon = CommonIcon::HISGRAY;
        }
    }

    return n;
}

long long ListPresenter::rowID() const
{
    return m_amblist.rowid;
}

bool ListPresenter::save()
{
    if (!requiresSaving()) return true;

    if (!isValid()) return false;

    auto d = m_amblist.getDate();

    if (m_amblist.isNew())
    {
        m_amblist.rowid = DbAmbList::insert(m_amblist, patient->rowid);
    }
    else
    {
		if (m_amblist.signature_bitmap.size()
            && !ModalDialogBuilder::askDialog("Промяната на амбулаторния лист ще направи подписа невалиден. Сигурни ли сте, че искате да продължите?")
        ){
            return false;
		}

        m_amblist.signature_bitmap.clear();

        view->setSignature({});

        DbAmbList::update(m_amblist);
    }

    edited = false;

    refreshTabName();

    view->showAddPlannedButton(DbTreatmentPlan::getActiveTreatmentPlan(patient->rowid));

    return true;

}

bool ListPresenter::isNew()
{
    return m_amblist.isNew();
}

void ListPresenter::print()
{
    printPrv(false);
}

void ListPresenter::pdfPrint()
{
    printPrv(true);
}

void ListPresenter::setAmbDateTime(const std::string& datetime)
{
    m_amblist.date = datetime;

    makeEditedOnTimeChange(false);
}

void ListPresenter::setTreatmentEndTime(const std::string& datetime)
{
    m_amblist.treatment_end = datetime;

    makeEditedOnTimeChange(true);
}

void ListPresenter::checkPention()
{
    pentionService.sendRequest(*patient);
}

void ListPresenter::addFinancialReceipt()
{
    if (isNew()) {
        ModalDialogBuilder::showMessage(
            "Запазете амбулаторния лист преди да пуснете опис на касов бон" 
        );
        return;
    }

    FiscalReceiptPresenter p(rowID());
    p.openDialog();
}


void ListPresenter::setOther(int code)
{
    auto DO = [](Tooth& t) mutable
    {
        t.setStatus(Dental::Restoration, false);
        t.setSurface(Dental::Restoration, Dental::Distal, true);
        t.setSurface(Dental::Restoration, Dental::Occlusal, true);
    };

    auto MO = [](Tooth& t) mutable
    {
        t.setStatus(Dental::Restoration, false);
        t.setSurface(Dental::Restoration, Dental::Medial, true);
        t.setSurface(Dental::Restoration, Dental::Occlusal, true);
    };

    auto MOD = [](Tooth& t)
    {
        t.setStatus(Dental::Restoration, false);
        t.setSurface(Dental::Restoration, Dental::Distal, true);
        t.setSurface(Dental::Restoration, Dental::Occlusal, true);
        t.setSurface(Dental::Restoration, Dental::Medial, true);
    };

    auto& teeth = m_amblist.teeth;

    for (auto idx : m_selectedIndexes)
    {

        auto& tooth = m_amblist.teeth[idx];

        switch (code)
        {
            case OtherInputs::DO: DO(tooth); break;
            case OtherInputs::MO: MO(tooth); break;
            case OtherInputs::MOD: MOD(tooth); break;
            case OtherInputs::removeC: tooth.setStatus(Dental::Caries, false); break;
            case OtherInputs::removeO: tooth.setStatus(Dental::Restoration, false); break;
            case OtherInputs::removeBridge:
                teeth.removeBridgeOrSplint({ idx });
                break;
            case OtherInputs::removeAll:
                teeth.removeEveryStatus({ idx });
                break;
            case OtherInputs::removeDsn:
                tooth.setStatus(Dental::HasSupernumeral, false);
                break;
        }
    }

    for (int i = 0; i < 32; i++)
    {
        view->repaintTooth(ToothPaintHint{ m_amblist.teeth[i], patient->teethNotes[i] });
    }

    statusChanged();
}

void ListPresenter::setToothStatus(Dental::StatusType t, int code, bool supernumeral)
{
    //show multiple teeth warning message
    if (
        m_selectedIndexes.size() == 1 &&
        t == Dental::StatusType::General &&
        (code == Dental::Bridge || code == Dental::Splint) &&
        m_checkModel.generalStatus[code] == CheckState::unchecked
        )
    {
        ModalDialogBuilder::showMessage("За да добавите този статус изберете няколко зъба едновременно");
        return;
    }

    bool state{ false };

    auto& checkModel = supernumeral ? m_dsnCheckModel : m_checkModel;

    switch (t)
    {
        case Dental::StatusType::General: state = checkModel.generalStatus[code] != CheckState::checked; break;
        case Dental::StatusType::Restoration: state = checkModel.restorationStatus[code] != CheckState::checked; break;
        case Dental::StatusType::Caries: state = checkModel.cariesStatus[code] != CheckState::checked; break;
        case Dental::StatusType::DefectiveRestoration: state = checkModel.defRestoStatus[code] != CheckState::checked; break;
        case Dental::StatusType::NonCariesLesion: state = checkModel.nonCariesStatus[code] != CheckState::checked; break;
        case Dental::StatusType::Mobility: state = checkModel.mobilityStatus[code] != CheckState::checked; break;
    }

    m_amblist.teeth.setStatus(m_selectedIndexes, t, code, state, supernumeral);

    if (t == Dental::StatusType::General)
    {
        if (code == Dental::Temporary) {
            refreshProcedureView(); //updates the teeth num
        }

        for (int i = 0; i < 32; i++) {
            view->repaintTooth(ToothPaintHint(m_amblist.teeth[i], patient->teethNotes[i]));
        }
    }

    statusChanged();
}

void ListPresenter::setSelectedTeeth(const std::vector<int>& SelectedIndexes)
{
    m_selectedIndexes = SelectedIndexes;

    m_checkModel = CheckModel(m_amblist.teeth.getSelectedTeethPtr(SelectedIndexes));
    m_dsnCheckModel = CheckModel(m_amblist.teeth.getSelectedDsnPtr(SelectedIndexes));

    view->setCheckModel(m_checkModel, m_dsnCheckModel);

    if(m_selectedIndexes.size() == 1){
        surf_presenter.setTooth(m_amblist.teeth[m_selectedIndexes[0]], patient->teethNotes[m_selectedIndexes[0]].size());
        view->hideSurfacePanel(false);
    }
    else {
        view->hideSurfacePanel(true);
    }

    view->hideControlPanel(m_selectedIndexes.empty());

}

void ListPresenter::historyRequested()
{
    if (bulkRequester.awaitingReply())
    {
        ModalDialogBuilder::showMessage("Моля изчакайте, очаква се отговор от сървъра");
        return;
    }

    PatientHistoryPresenter pr(*patient);

    auto result = pr.openDialog();

	view->setNotes(patient->teethNotes);

    calculateNhifPackage();

    if (std::holds_alternative<std::monostate>(result)) {
        return;
    }

    if (std::holds_alternative<std::vector<Procedure>*>(result)) {
        for (auto& nhifProcedure : patient->PISHistory.value()) {
            nhifProcedure.applyPISProcedure(m_amblist.teeth);
        }
    }

    if (std::holds_alternative<ToothContainer>(result)) {
        m_amblist.teeth.copyFromHis(std::get<ToothContainer>(result));
    }


    for (int i = 0; i < 32; i++) {
        view->repaintTooth(ToothPaintHint(m_amblist.teeth[i], patient->teethNotes[i]));
    }

    statusChanged();
}

void ListPresenter::openDetails(int toothIdx)
{
    if (toothIdx < 0 || toothIdx > 31) return;

    DetailedStatusPresenter d(toothIdx, *patient);

    d.open();

    patient->teethNotes[toothIdx] = d.getNote();
    view->setNotes(patient->teethNotes);
    surf_presenter.setTooth(m_amblist.teeth[m_selectedIndexes[0]], patient->teethNotes[m_selectedIndexes[0]].size());
}

void ListPresenter::openDetails()
{
    if (m_selectedIndexes.size() != 1) {
        return;
    }
    
    openDetails(m_selectedIndexes[0]);
    view->focusTeethView(true);
}

void ListPresenter::refreshProcedureView()
{
    if (view == nullptr) return;

    m_amblist.procedures.refreshTeethTemporary(m_amblist.teeth);

    calculateNhifPackage();

    view->setProcedures(m_amblist.procedures.list());
}

void ListPresenter::addProcedure()
{
    //making a copy to apply the procedures before adding a new one
    ToothContainer teethCopy = m_amblist.teeth;

    for (auto& p : m_amblist.procedures) {
        p.applyProcedure(teethCopy);
    }

    ProcedureDialogPresenter p
    {
        teethCopy.getSelectedTeethPtr(m_selectedIndexes),
        m_amblist.date,
        ProcedureDialogPresenter::NhifData{
            patient->turns18At(),
            patient->canBePregnant(m_amblist.getDate()),
            m_amblist.nhifData.specification
        }
    };

    auto procedures = p.openDialog();

    if (procedures.empty()) return;

    m_amblist.procedures.addProcedures(procedures);

    if (view == nullptr) return;

    dynamicNhifConversion();

    putExamFirst();

	syncAmbDate(procedures[0].date);

    makeEdited();

    refreshProcedureView();
}

void ListPresenter::addPlannedProcedure()
{
    std::set<long long> exclude; //excluding already added ones

    for(auto& p : m_amblist.procedures){
        exclude.insert(p.planned_procedure_idx);
    }

    auto planned = DbTreatmentPlan::getPendingProcedures(patient->rowid, exclude);

    if(planned.size() == 0) {

        setTreatmentAsCompleted();

        return;
    }

	auto sheetDate = m_amblist.getDate();
	auto currentDate = Date::currentDate();

    for(auto& p : planned){
		p.date = sheetDate.isTheSameMonthAs(currentDate) ? currentDate : Date(m_amblist.treatment_end);
        p.LPK = User::substitute() ? User::substitute()->LPK : User::doctor().LPK;

        if (User::settings().forceNoFinancingSource) {
            p.financingSource = FinancingSource::None;
        }
	 }

    auto selected = ModalDialogBuilder::selectProcedures(planned, FinancingSource::University);

    if(!selected) return;

    for(auto& p : *selected){
        m_amblist.procedures.addProcedure(p);
    }

    if(selected->size() == planned.size()){ setTreatmentAsCompleted();}

    refreshProcedureView();

    makeEdited();
}

void ListPresenter::editProcedure(int index)
{
    if (index < 0 || index >= m_amblist.procedures.size()) return;

    auto& m_for_edit = m_amblist.procedures.at(index);

    ProcedureEditorPresenter p(m_for_edit, patient->turns18At());

    auto result = p.openDialog();

    if (!result) return;

    auto& m = result.value();

    m_amblist.procedures.replaceProcedure(m, index);

    dynamicNhifConversion();

    syncAmbDate(m_amblist.procedures[index].date);

    makeEdited();

    refreshProcedureView();
}

void ListPresenter::deleteProcedure(int index)
{
    auto success = m_amblist.procedures.removeProcedure(index);

	if (!success) return;

    dynamicNhifConversion();

    makeEdited();

    refreshProcedureView();
}

void ListPresenter::moveProcedure(int from, int to)
{
    if(!m_amblist.procedures.moveProcedure(from, to)) return;

    makeEdited();

    view->setProcedures(m_amblist.procedures.list());
}

void ListPresenter::showAppliedStatus()
{
    auto& procedures = m_amblist.procedures.list();

    if (procedures.empty()) {
        ModalDialogBuilder::showMessage(
            "Добавете поне една процедура"
        );
        return;
    }

    std::vector<HisSnapshot> result;

    result.reserve(procedures.size()+1);

    result.emplace_back();

    result.back().teeth = m_amblist.teeth;
    result.back().date = m_amblist.getDate();
    result.back().procedure_name = "Начален орален статус";

    for (auto& p : procedures)
    {
        result.emplace_back();

        auto& snapshot = result.back();

        snapshot.date = p.date;

        snapshot.affected_teeth = p.getArrayIndexes();
        snapshot.procedure_name = p.code.name();
        snapshot.procedure_diagnosis = p.diagnosis.icd.name();
        snapshot.procedure_note = p.notes;
        snapshot.financing = p.financingSource;
        snapshot.teeth = result[result.size()-2].teeth;

        p.applyProcedure(snapshot.teeth);
    }

    ModalDialogBuilder::showSnapshots(result);

}

void ListPresenter::showSignature()
{
    SignatureViewDialog d(m_amblist.signature_bitmap, m_amblist.signature_data);
    d.exec();

    if(d.removeSignature()){
        setSignature({}, "");
	}
}


void ListPresenter::addMedicalNotice()
{

    if (m_amblist.nrn.empty()) {
        ModalDialogBuilder::showMessage(
            "За да издадете медицинска бележка, "
            "първо изпратете амбулаторния лист към НЗИС"
        );
        return;
    }

    auto result = ModalDialogBuilder::openDialog(MedicalNotice());

    if (!result) return;

    m_amblist.medical_notices.push_back(*result);

    view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);

    if (!m_amblist.isNew()) {
        DbMedicalNotice::save(m_amblist.medical_notices, m_amblist.rowid);
    }

    sendMedicalNoticeToHis(m_amblist.medical_notices.size() - 1);

}

void ListPresenter::editMedicalNotice(int index)
{
    auto& nList = m_amblist.medical_notices;

    if (index < 0 || index >= nList.size()) return;

    auto result = ModalDialogBuilder::openDialog(nList[index]);

    if (!result) return;

    nList[index] = *result;

    if (isCurrent()) view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);


    if (!m_amblist.isNew()) {
        DbMedicalNotice::save(m_amblist.medical_notices, m_amblist.rowid);
    }
}


void ListPresenter::sendMedicalNoticeToHis(int index)
{
    if (m_amblist.nrn.empty()) 
    {
        ModalDialogBuilder::showMessage("За да издадете медицинска бележка, първо изпратете амбулаторния лист в НЗИС");
        return;
    }

    auto& notice = m_amblist.medical_notices[index];

    eMedicalNoticeIssue.sendRequest(notice, *patient, m_amblist.nrn,
        [=, this](const std::string& nrn) {

            if (nrn.empty()) return;

            m_amblist.medical_notices[index].nrn = nrn;
            
            DbMedicalNotice::save(m_amblist.medical_notices, m_amblist.rowid);

            ModalDialogBuilder::showMessage("Медицинската бележка е изпратено успешно");

            if (isCurrent()) view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);

        }
    );
}

void ListPresenter::removeMedicalNotice(int index)
{

    auto& nList = m_amblist.medical_notices;

    if (nList[index].nrn.empty()) {

        nList.erase(nList.begin() + index);

        if (!m_amblist.isNew()) {
            DbMedicalNotice::save(m_amblist.medical_notices, m_amblist.rowid);
        }

        if (isCurrent()) view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);

        return;
    }

    eMedicalNoticeCancel.sendRequest(nList[index].nrn, [=, this](bool success)
        {
            if (!success) return;

            m_amblist.medical_notices.erase(m_amblist.medical_notices.begin() + index);

            DbMedicalNotice::save(m_amblist.medical_notices, m_amblist.rowid);

            ModalDialogBuilder::showMessage("Медицинската бележка е анулирана успешно!");

            if (isCurrent()) view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);
        }
    );
}
void ListPresenter::addReferral(ReferralType type)
{

    if (!User::hasNhifContract()) {
        ModalDialogBuilder::showMessage(
            "Текущият лекар няма сключен договор с НЗОК"
        );

        return;
    }

    if (m_amblist.nrn.empty() && Referral::isNrnType(type)) {
        ModalDialogBuilder::showMessage(
            "За да издадете това направление, "
            "първо изпратете амбулаторния лист към НЗИС"
        );
        return;
    }

    if (type == ReferralType::Form3 || type == ReferralType::Form3A) {
        for (auto& r : m_amblist.referrals)
        {
            if (r.type == ReferralType::Form3 || type == ReferralType::Form3A) {
                ModalDialogBuilder::showMessage(
                    "Позволено е максимум едно направление от тип бл.3 или бл.3А"
                );
                return;
            }
        }
    }
    /*
    else if(type == ReferralType::MDD4)
    {
        int mddCounter = 0;

        for (auto& r : m_amblist.referrals)
        {
            if (r.type == ReferralType::MDD4) mddCounter++;
        }

        if (mddCounter >= 2) {
            ModalDialogBuilder::showMessage(
                "Позволени са максимум две направления за медико-диагностична дейност"
            );
            return;
        }
    }
    */
    else if(type == ReferralType::MH119)
    {
        for (auto& r : m_amblist.referrals)
        {
            if (r.type == ReferralType::MH119) {

                ModalDialogBuilder::showMessage(
                    "Позволено е максимум по едно направление от тип 119 МЗ"
                );
                return;
            }
        }

        if(patient->insuranceStatus && patient->insuranceStatus->status != Insured::Yes) {
            bool answer = ModalDialogBuilder::askDialog(
                "Пациентът не е здравноосигурен. Желаете ли да издадете направление за СИДП въпреки това?"
			);

			if (!answer) return;
		}
    }

    ReferralPresenter p(m_amblist, type);

    auto result = p.openDialog();

    if (!result) return;

    m_amblist.referrals.push_back(*result);

    view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);

    dynamicNhifConversion();
   
    refreshTabName();

    if (m_amblist.isNew()) return;
        
    DbReferral::saveReferrals(m_amblist.referrals, m_amblist.rowid);
    
    if (!m_amblist.referrals.back().isNrnType()) return;

    sendReferralToHis(m_amblist.referrals.size() - 1);
}

void ListPresenter::editReferral(int index)
{

    ReferralPresenter p(m_amblist, m_amblist.referrals[index]);

    auto result = p.openDialog();

    if (!result) return;

    m_amblist.referrals[index] = *result;

    view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);

    if (!m_amblist.isNew()) {
        DbReferral::saveReferrals(m_amblist.referrals, m_amblist.rowid);
    }
}


void ListPresenter::printReferral(int index)
{
    auto& ref = m_amblist.referrals[index];

    if (ref.isNrnType()) {
        
        if (ref.type != ReferralType::MDD4) return;

        if (!ref.isSentToHIS() &&
            !ModalDialogBuilder::askDialog(
                "Направлението не е изпратено към НЗИС. "
                "Сигурни ли сте, че искате да го принтирате?"
            )
        )
        {
            return;
        }
    }


    Print::referral(m_amblist.referrals[index], *patient.get(), m_amblist.getNumber());
}

void ListPresenter::sendReferralToHis(int index)
{
    auto& ref = m_amblist.referrals[index];

    if (!ref.isNrnType()) return;

    if (m_amblist.nrn.empty()) {
        ModalDialogBuilder::showMessage("За да издадете направление, първо изпратете амбулаторния лист в НЗИС");
        return;
    }

    if (ref.nrn.empty())
    {
        eReferralIssueService.sendRequest(
            m_amblist.nrn,
            *patient.get(),
            m_amblist.referrals[index],
            [=, this](const std::string& nrn) {

                if (nrn.empty()) return;

                m_amblist.referrals[index].nrn = nrn;

                refreshTabName();

                ModalDialogBuilder::showMessage("Направлението е изпратено успешно");

                DbReferral::saveReferrals(m_amblist.referrals, m_amblist.rowid);

                if (isCurrent()) {
                    view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);
                }
            }
        );

        return;
    }
}


void ListPresenter::removeReferral(int index)
{
    auto& r = m_amblist.referrals[index];

    if (!r.isNrnType() || !r.isSentToHIS())
    {
        auto& rList = m_amblist.referrals;

        rList.erase(rList.begin() + index);

        if(isCurrent()) view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);

        dynamicNhifConversion();

        refreshTabName();

        if (!m_amblist.isNew()) {
            DbReferral::saveReferrals(m_amblist.referrals, m_amblist.rowid);
        }

        return;
    }

    if (r.isSentToHIS()) {

        eReferralCancelService.sendRequest(r.nrn,
            [=, this](bool success) {

                if (!success) return;

                m_amblist.referrals.erase(m_amblist.referrals.begin() + index);

                ModalDialogBuilder::showMessage("Направлението е анулирано успешно");
                
                DbReferral::saveReferrals(m_amblist.referrals, m_amblist.rowid);

                dynamicNhifConversion();

                if(isCurrent()) view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);

                refreshTabName();

               
            }
        );
    }
}

void ListPresenter::setNhifData(const NhifSheetData& data)
{
    m_amblist.nhifData = data;
    makeEdited();
}

void ListPresenter::createInvoice()
{
    if (m_amblist.procedures.empty()) {
        TabPresenter::get().openInvoice(patient->rowid, {});
        return;
    }

    auto selectedProcedures = ModalDialogBuilder::selectProcedures(m_amblist.procedures.list(), FinancingSource::Patient);

    if (!selectedProcedures.has_value()) {
        return;
    }

    for(auto& p : *selectedProcedures){

        auto price = p.planned_procedure_idx ?
            DbTreatmentPlan::getPlannedProcedurePrice(p.planned_procedure_idx)
            :
            User::getPrice(p.code.code());


        p.price = p.planned_procedure_idx == 0 ?
            p.getPriceMultiplier() * price.second
            :
			price.second;

    }

    TabPresenter::get().openInvoice(patient->rowid, selectedProcedures.value());
}

void ListPresenter::createPerioMeasurment()
{
    TabPresenter::get().openPerio(*this->patient.get());
}

void ListPresenter::createPrescription()
{
    TabPresenter::get().openPerscription(*this->patient.get());
}

void ListPresenter::createTreatmentPlan()
{
    TabPresenter::get().openTreatmentPlan(*this->patient.get());
}

void ListPresenter::createSickLeave()
{
    auto number = DbSickLeave::getNumber();

    if (!number) {
        ModalDialogBuilder::showMessage("Не са открити свободни номера за болнични листове");
        return;
    }

    SickLeaveDialog d(SickLeave{});

    auto result = d.getResult();

    if (!result) return;

    m_amblist.sickLeave_notices.push_back(result.value());
    DbSickLeave::saveSickLeave(m_amblist.sickLeave_notices, m_amblist.rowid);
    view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);

    if (m_amblist.nrn.size()) {
        sendSickLeaveToNSSI(m_amblist.sickLeave_notices.size() - 1);
    }
}

void ListPresenter::editSickLeave(int index)
{
    SickLeaveDialog d(m_amblist.sickLeave_notices[index]);

    auto result = d.getResult();

    if (!result) return;

    m_amblist.sickLeave_notices[index] = result.value();
    DbSickLeave::saveSickLeave(m_amblist.sickLeave_notices, m_amblist.rowid);
    view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);
}

void ListPresenter::removeSickLeave(int index)
{
    auto& sl = m_amblist.sickLeave_notices[index];

    if (!sl.number) {
        m_amblist.sickLeave_notices.erase(m_amblist.sickLeave_notices.begin() + index);
        DbSickLeave::saveSickLeave(m_amblist.sickLeave_notices, m_amblist.rowid);
        view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);
        return;
    }

    auto reason = ModalDialogBuilder::inputDialog(
		"Основание за анулиране на болничен лист:",
		"Анулиране на болничен лист"
	);

    if (reason.empty()) return;

    sickLeaveService.sendRequest(*patient.get(), sl, m_amblist.nrn, reason, [=, this](long long number) {

        if (!number) return;

        m_amblist.sickLeave_notices[index].isCancelled = true;

        DbSickLeave::saveSickLeave(m_amblist.sickLeave_notices, m_amblist.rowid);

         ModalDialogBuilder::showMessage("Болничният лист е анулиран успешно");

        if (!isCurrent()) return;

        view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);

    });
}

void ListPresenter::printSickLeave(int index)
{
    Print::sickLeave(*patient.get(), m_amblist.sickLeave_notices.at(index), m_amblist.nrn, std::string());
}

void ListPresenter::saveSickLeaveAsPDF(int index)
{
    auto path = FilePaths::get(m_amblist.sickLeave_notices.at(index), *patient.get());

    bool success = Print::sickLeave(*patient.get(), m_amblist.sickLeave_notices.at(index), m_amblist.nrn, path);

    if (success) {
        ModalDialogBuilder::openExplorer(path);
    }
}

void ListPresenter::sendSickLeaveToNSSI(int index)
{
    if (m_amblist.nrn.empty()) {
        ModalDialogBuilder::showMessage("Първо изпратете амбулаторния лист към НЗИС");
        return;
    }

    auto& sl = m_amblist.sickLeave_notices[index];
    auto number = DbSickLeave::getNumber();

    if (!number) {
        ModalDialogBuilder::showMessage("Не са открити свободни уникални номера за болнични листове");
        return;
    }

    sl.number = number; //setting temporary number

    sickLeaveService.sendRequest(*patient.get(), sl, m_amblist.nrn, {}, [=, this](long long number) {

        if (!number) return;

        m_amblist.sickLeave_notices[index].number = number;

        DbSickLeave::saveSickLeave(m_amblist.sickLeave_notices, m_amblist.rowid);

        ModalDialogBuilder::showMessage("Болничният лист е изпратен успешно");

        auto& [first, last] = User::practice().sickLeaveNumbers;

        auto count = DbSickLeave::getFreeNumberCount(first, last);

        if (count < 5) {
            ModalDialogBuilder::showMessage("Оставащ брой уникални номера на болнични листове: " + std::to_string(count));
        }

        if (!isCurrent()) return;

        view->setAdditionalDocuments(m_amblist.referrals, m_amblist.medical_notices, m_amblist.sickLeave_notices);

    });

    sl.number = 0; //resetting it back, because we have to take it from the callback to be sure
}

void ListPresenter::printDeclarations()
{
    std::vector<std::pair<long long, std::string>> menuOptions;

    if (User::hasNhifContract()) {
        menuOptions = {
            {FilePaths::Denture, "Декларация за тотални протези"},
            {FilePaths::HIRBNo, "Декларация за валидна здравна книжка"}
        };
    };

    menuOptions.push_back({FilePaths::Consent, "Информирано съгласие" });
    menuOptions.push_back({ FilePaths::GDPR, "Декларация за GDPR" });

    for (auto& [rowid, title] : DbPractice::getDeclarationList(User::practice().rziCode))
    {
        menuOptions.push_back({ FilePaths::Custom + rowid, title });
    }

    if (User::isAdmin()) {
        menuOptions.push_back({ FilePaths::Custom, "Добави шаблон за декларация" });
    }

    view->setDeclarationMenuOptions(menuOptions);

}

void ListPresenter::printDeclaration(long long index)
{
    if (index == FilePaths::Custom) {

        DeclarationTemplateDialog d({});
        
        auto result = d.getResult();

        if (result) {
            DbPractice::insertDeclaration(result.value(), User::practice().rziCode);
        }

        return;
    }


    //choose signing, if enabled
    bool pdfSign = false;
    std::string filepath;

    if(User::signatureTablet().isPDFconfigured())
    {
        int dResult = ModalDialogBuilder::openButtonDialog({
            "Подписване с пен таблет",
            "Принтиране"
            } , 
            "Изберете формат"
        );

        if (dResult == -1) {
            return;
        }
        else if(dResult == 0) {

            pdfSign = true;

            filepath = FilePaths::get(static_cast<FilePaths::DeclarationType>(index), *patient);

            if (filepath.empty()) return;
        }
    }

     bool success = false;

    //predefined declarations:
    if (index < FilePaths::Custom) {
        switch(index)
        {
            case FilePaths::DeclarationType::Denture: 
                success = Print::printDentureDeclaration(patient.get(), &m_amblist, filepath); break;
            case FilePaths::DeclarationType::HIRBNo: 
                success = Print::printHirbNoDeclaration(patient.get(), filepath); break;
            case FilePaths::DeclarationType::Consent: 
                success = Print::consent(*patient, filepath); break;
            case FilePaths::DeclarationType::GDPR: 
                success = Print::gdpr(*patient, filepath); break;
            default: return;
        }
    }
    else {

        auto d = DbPractice::getDeclaration(index - FilePaths::Custom);

        if (!d.rowid) return;

        success = Print::printDeclarationTemplate(d, *patient, filepath);
    }

    if (success && pdfSign) {
        User::signatureTablet().signPdf(filepath);
    }
}

void ListPresenter::hisButtonPressed()
{
    
	if (m_amblist.nrn.empty() || !m_amblist.his_updated)
    {
        sendToHis();
        return;
	}

    //HIS Cancel
    if (m_amblist.nrn.size()) { cancelHisAmbList(); }
}

void ListPresenter::cancelHisAmbList()
{
    eDentalCancelService.sendRequest(m_amblist.nrn,
        [&](bool success) {

            if (!success) return;

            m_amblist.nrn.clear();
            m_amblist.signature_bitmap.clear();
            m_amblist.signature_data.clear();
            m_amblist.procedures.clearRemovedProcedures();

            for (auto& p : m_amblist.procedures) {
                p.his_index = 0;
            }

            m_amblist.referrals.clear();
            m_amblist.medical_notices.clear();

            DbAmbList::update(m_amblist);

            refreshTabName();

            ModalDialogBuilder::showMessage("Амбулаторният лист е анулиран успешно");

            if (isCurrent())
            {
                setDataToView();
            }

            bulkRequester.sendRequest(*patient, {BulkRequester::HISDentalHistory});
        });
}

void ListPresenter::sendToHis(bool patientIsSigner)
{
    if(m_amblist.procedures.empty() &&
		m_amblist.referrals.empty()&&
		m_amblist.medical_notices.empty() &&
        ModalDialogBuilder::askDialog(
            "Амбулаторният лист е празен. Сигурни ли сте, че искате да го изпратите към НЗИС?"
		) == false
        )
    {
        return;
	}

    if (m_amblist.treatment_end.empty()) {
        m_amblist.treatment_end = FreeFn::getTimeStampUTC();
    }

    //HIS Open
    if (m_amblist.nrn.empty()) {

        if (!save()) return;

        eDentalOpenService.sendRequest(
            m_amblist,
            *patient,
            patientIsSigner,
            [&](auto& nrn, auto& seqIdxPair, bool outOfSync) {

                if (nrn.empty()) {
                    return;
                }

                if (outOfSync) {
                    fetchListProcedures(nrn);
                    return;
                }

                m_amblist.nrn = nrn;

                for (auto& [sequence, hisIdx] : seqIdxPair) {

                    m_amblist.procedures[sequence].his_index = hisIdx;
                }

                m_amblist.his_updated = !outOfSync;

                DbAmbList::update(m_amblist);

                refreshTabName();

                if (isCurrent())
                {
                    setHisButtonToView();
                    view->setProcedures(m_amblist.procedures.list());
                }

                ModalDialogBuilder::showMessage("Амбулаторният лист е изпратен към НЗИС успешно");

                bulkRequester.sendRequest(*patient, {BulkRequester::HISDentalHistory});
            },
            [&](const std::vector<unsigned char>& sig_bitmap, const std::string& sig_data) { setSignature(sig_bitmap, sig_data); }
        );

        return;
    }

    //HIS Update

    if (!isValid()) return;

    eDentalAugmentService.sendRequest(
        m_amblist,
        *patient,
        patientIsSigner,
        [&](auto& procedureIdx)
        {
            m_amblist.his_updated = true;
            m_amblist.procedures.clearRemovedProcedures();

            for (auto& [sequence, hisIdx] : procedureIdx)
            {
                m_amblist.procedures[sequence].his_index = hisIdx;
            }

            DbAmbList::update(m_amblist);

            edited = false;

            refreshTabName();

            if (isCurrent())
            {
                setHisButtonToView();
                view->setProcedures(m_amblist.procedures.list());
            }

            ModalDialogBuilder::showMessage("Амбулаторният лист е коригиран успешно");

            bulkRequester.sendRequest(*patient, {BulkRequester::HISDentalHistory});
        },
        [&](const std::vector<unsigned char>& sig_bitmap, const std::string& sig_data) {

            setSignature(sig_bitmap, sig_data);
            DbAmbList::update(m_amblist);
            edited = false;
        }
    );


}

void ListPresenter::syncWithHis()
{
    if(m_amblist.nrn.size()){
        fetchListProcedures(m_amblist.nrn);
    }
}


ListPresenter::~ListPresenter()
{
	bulkRequester.setCallback(nullptr);

    if (isCurrent()){
        view->setPresenter(nullptr);
    }
}
