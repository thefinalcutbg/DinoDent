#pragma once

#include <vector>
#include "TabPresenter.h"
#include "BrowserPresenter.h"
#include "Network/HIS/UpdateMedications.h"
#include "Network/HIS/EPrescription.h"
#include "Network/HIS/RegSubstituteService.h"

class DinoDent;

class MainPresenter
{
	DinoDent* view{nullptr};

	UpdateMedications med_update_service;
	EPrescription::eRxFetch eRx_service;
    RegSubstituteService regSub_service;
	static MainPresenter s_singleton;

	MainPresenter(){}

    std::string getUserLabel();
	bool firstTimeLogic(); //returns false if there are no practices

public:

	static MainPresenter& get() { return s_singleton; }

	void setView(DinoDent* view);
	void printPressed();
	void newAmbPressed();
	void newPerioPressed();
	void newPrescriptionPressed();
	void openCalendar();
	void showBrowser();
	void pisDialog();
	void statisticPressed();
	void settingsPressed();
	void newInvoicePressed();
    void notificationPressed();
    void newTreatmentPlan();
	void pdfPressed();
	bool save();
	void logOut();
	void userSettingsPressed();
    void substituteAction();
	//returns false when user selects cancel, otherwise returns true
	bool closeAllTabs();


};

