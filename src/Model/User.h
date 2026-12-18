#pragma once

#include <string>
#include <map>
#include "UserStructs.h"
#include "Printer/SignatureTablet.h"

struct Issuer;

namespace User
{
	void initialize();

	bool isValid();
	const Practice& practice();
	const Settings& settings();
	const Doctor& doctor();
    std::optional<Doctor>& substitute();
	SignatureTablet& signatureTablet();
	void setCurrentDoctor(const Doctor& doctor);
    void setCurrentPractice(const Practice& practice);
	void resetUser();
    bool isCurrentUser(const std::string& LPK);
	bool isAdmin();
	void refereshPracticeDoctor();
	std::string getNameFromLPK(const std::string& LPK, bool prefix = true);
	void addDoctorNames(const std::map<std::string, std::string>& names);
    std::pair<double, double> getPrice(const std::string& achiCode);
	bool hasNhifContract();
	bool isIncognito();
	void setIncognito(bool incognito);
};

