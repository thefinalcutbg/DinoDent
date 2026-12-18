#include <TinyXML/tinyxml.h>
#include <QDateTime>

#include "HisService.h"
#include "Network/signer.h"
#include "Network/GetHSM.h"
#include "Network/NetworkManager.h"
#include "HisToken.h"
#include "View/ModalDialogBuilder.h"
#include "Model/User.h"
#include "Model/FreeFunctions.h"
#include "Model/Patient.h"
#include "Model/Dental/AmbList.h"
#include "Model/Dental/ToothUtils.h"
#include "Presenter/NewDocPresenter.h"
#include "HISHistoryAlgorithms.h"

void HisService::abortRequest()
{
	getReply(std::string{});
}

bool HisService::sendRequestToHis(const std::string& contents, const std::string& patientSignature)
{
	if (awaiting_reply) return false;

	if (HisToken::getToken().empty()) {
		return HisToken::requestToken(this, contents, patientSignature, !show_dialogs);
	}

	auto signedMsg = signMessage(buildMessage(contents, patientSignature));

	if (signedMsg.empty()) return false;

	awaiting_reply = true;

	NetworkManager::sendRequestToHis(
		  this, 
		  signedMsg, 
		  HisToken::getToken(), 
		  hisUrl + servicePath
	);

	return true;
	
}

bool HisService::sendRequestToHisNoAuth(const std::string& contents)
{
	NetworkManager::sendRequestToHisNoAuth(this, buildMessage(contents), hisUrl + servicePath);
	return true;
}

std::string HisService::signMessage(const std::string& message)
{
	auto hsm = GetHSM::get(show_dialogs);

	if (!hsm) { 
		show_dialogs = false;  //to not show multiple dialogs
		return std::string{}; 
	}

	return Signer::signEnveloped(message, hsm->takePrivateKey(), hsm->x509ptr(), true);
}

std::string HisService::buildMessage(const std::string& contents, const std::string& patientSig)
{

	constexpr const char* softwareName = "DinoDent";

	std::string result;

	result.reserve(4000);

	result +=

	"<nhis:message "
		"xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\" "
		"xmlns:nhis=\"https://www.his.bg\" "
		"xsi:schemaLocation=\"https://www.his.bg/api/v1/NHIS-" + messageType + ".xsd\">"
	
			"<nhis:header>"
				"<nhis:sender value=\"2\"/>"
				"<nhis:senderId value=\"" + User::doctor().LPK + "\"/>"
				"<nhis:senderISName value=\"" + softwareName + "\"/>"
				"<nhis:recipient value=\"4\"/>"
				"<nhis:recipientId value=\"NHIS\"/>"
				"<nhis:messageId value=\"" + FreeFn::getUuid() + "\"/>"
				"<nhis:messageType value=\"" + messageType + "\"/>"
				"<nhis:createdOn  value=\"" + FreeFn::getTimeStampUTC() + "\"/>"
			"</nhis:header>"
		
			"<nhis:contents>"
				+contents+
			"</nhis:contents>"
				+patientSig +
	"</nhis:message>"
	
	;

	return result;
	
}

std::string HisService::subject(const Patient& p, bool isPregnant, bool isBreastfeeding)
{
	std::string middleNameTag = p.MiddleName.size()?
		"<nhis:middle value=\"" + p.MiddleName + "\"/>" : "";

	std::string preg_breastfeed;

	if (p.canBePregnant())
	{
		preg_breastfeed += bind("isPregnant", isPregnant);
		preg_breastfeed += bind("isBreastFeeding", isBreastfeeding);
	}

	int patientType = p.type == Patient::EU ? 5 : p.type;

	bool foreignCity = p.nationality() != "BG"; //nationality is also used as current city

	std::string subject =
	"<nhis:subject>"
		+ bind("identifierType", patientType)
		+ bind("identifier", p.id)
		+ bind("nhifInsuranceNumber", p.HIRBNo)
		+ bind("birthDate", p.birth.to8601())
		+ bind("gender", p.sex + 1)
		+ bind("nationality", p.nationality())
		+"<nhis:name>"
			+ bind("given", p.FirstName, true)
			+ bind("middle", p.MiddleName, true)
			+ bind("family", p.LastName, true)
		+"</nhis:name>"
		 "<nhis:address>"
			+ bind("country",p.nationality() )
			+ bind("county", foreignCity ? "" : p.city.getRegionCode())
			+ bind("ekatte", foreignCity ? "" : p.city.ekatte())
			+ bind("city", foreignCity ? p.foreigner->city : p.city.getString(), true)
			+ bind("line", FreeFn::escapeXml(p.getFullAddress()))
		+"</nhis:address>"
		+bind("phone", p.phone)
		+bind("email", p.email)
		+"<nhis:various>"
			+bind("age", p.getAge())
			+preg_breastfeed
		+ "</nhis:various>"
	"</nhis:subject>"
	;

	return subject;
}


std::string HisService::getQualificationElement(bool includeNhif)
{
	int nhifSpec = 0;
	int hisSpec = User::doctor().hisSpecialty.getIdx();

	if (includeNhif && User::hasNhifContract()) {
		nhifSpec = User::doctor().specialtyAsInt();
	}

	std::string result = "<nhis:qualification value=\"";

	switch (nhifSpec) {
		case 0:
			result += hisSpec ?
				std::to_string(User::doctor().hisSpecialty.getIdx())
				:
				"0000";
			break;
		case 61:
			result += "2079";
			break;
		case 62:
			result += "2083";
			break;
		case 64:
			result += "2081";
			break;
		case 68:
			result += "3088";
			break;
	}

	result += "\"";

	if (nhifSpec) {
		result += " nhifCode=\"" + std::to_string(nhifSpec) + "\"";
	}

	result += +"/>";

	return result;

}

std::string HisService::requester(bool nhif)
{

	std::string rhifAreaNumber;
	
	if (nhif) {
		rhifAreaNumber = bind("rhifAreaNumber", 
			User::practice().practice_address.getRhif() + 
			User::practice().practice_address.getHealthRegion());
	}

	std::string requester =
		"<nhis:requester>"
			"<nhis:pmi value=\"" + User::doctor().LPK + "\"/>"
			 + getQualificationElement(nhif) +
			"<nhis:role value=\"1\"/>"
			"<nhis:practiceNumber value=\"" + User::practice().rziCode + "\"/>"
			+ rhifAreaNumber + 
			"<nhis:nhifNumber value=\"" + User::practice().practice_address.getRhif() + "\"/>"
			"<nhis:phone value=\"" + User::doctor().phone + "\"/>"
		"</nhis:requester>"
		;
	return requester;

}

std::string HisService::performer(bool includeNhifQualification)
{

    bool hasSubstitute = User::substitute().has_value();

	std::string performer;
	performer += "<nhis:performer>";
	performer += bind("pmi", User::doctor().LPK);

    if(hasSubstitute){
        performer += bind("pmiDeputy", User::substitute()->LPK);
    }

	performer += getQualificationElement(includeNhifQualification);
    performer += bind("role", hasSubstitute ? 2 : 1);
	performer += bind("practiceNumber", User::practice().rziCode);
	performer += bind("nhifNumber", User::practice().practice_address.getRhif());
	performer += bind("phone", User::doctor().phone);
	performer += "</nhis:performer>";
		
	return performer;
}

std::string HisService::getToothStatus(const Tooth& tooth)
{
	std::string result;

	std::vector<std::string> statuses = tooth.getHISStatus();

	if (statuses.empty()) return result;

	result += "<nhis:tooth>";
	result += bind("toothIndex", ToothUtils::getToothNumber(tooth.index(), tooth[Dental::Temporary]));
	
	if (tooth.isSupernumeral()) {
		result += bind("supernumeralIndex", 1);
	}

	for (auto& s : statuses)
	{
		result += "<nhis:condition>";

		result += bind("code", s);

		result += "</nhis:condition>";
	}

	result += "</nhis:tooth>";

	return result;
}

std::string HisService::getMedicalStatus(const Patient& p)
{
	std::string result;

	result += openTag("medicalStatus");

	for (auto& allergy : p.allergies)
	{
		if (allergy.nrn.empty()) continue;

		result += bind("nrnAllergy", allergy.nrn);
	}

	for (auto& condition : p.medStats.condition) {

		if (condition.nrn.empty()) continue; 

		result += bind("nrnCondition", condition.nrn);

	}

	//auto note = p.getMedStatusStr(); <-refactor it

//	if (note.size()) {
//		result += bind("note", note);
//	}

	result += closeTag("medicalStatus");

	return result;
}

std::string HisService::getProcedure(const Procedure& p, const ToothContainer& teeth, ToothContainer& teethChanged, int sequence)
{
	if (!p.isHisSupported()) return std::string();

	std::string result;
	result.reserve(200);

	result += "<nhis:dentalProcedure>";

	result += bind("sequence", sequence);

	if (p.his_index) {
		result += bind("index", p.his_index);
	}

	result += bind("code", p.code.code());
	result += bind("type", p.code.achiBlock());

	if (p.code.type() == ProcedureType::Anesthesia)
	{
		result += bind("duration", std::get<AnesthesiaMinutes>(p.param).minutes);
	}

	result += bind("datePerformed", p.date.to8601());

	result += bind("financingSource", static_cast<int>(p.financingSource));

	auto teethPtrList = p.applyProcedure(teethChanged);

	for (auto t : teethPtrList) {
		result += getToothStatus(*t);
	}

	result += bind("note", p.notes, true);
	
	if (p.diagnosis.icd.isValid() != 0) {

		result += "<nhis:diagnosis>";
		result += bind("code", p.diagnosis.icd.code());
		result += bind("note", p.diagnosis.additional_descr, true);
		result += "</nhis:diagnosis>";

	}
	
	result += "</nhis:dentalProcedure>";

	return result;
}

std::string HisService::bind(const std::string& name, double value)
{
	return value ? bind(name, FreeFn::formatDouble(value)) : "";
}

std::string HisService::bind(const std::string& name, const char* value, bool isUserInput)
{
    if (value == nullptr || std::string(value).empty()) return "";

    return bind(name, std::string{ value }, isUserInput);
}

std::string HisService::openTag(const std::string& tag)
{
	return "<nhis:" + tag + ">";
}

std::string HisService::closeTag(const std::string tag)
{
	return "</nhis:" + tag + ">";
}

std::pair<std::string, std::vector<unsigned char>> HisService::generatePatientSignature(const std::string& dentalTreatment, const Patient& patient, bool patientIsSigner)
{
	if (dentalTreatment.empty()) return {};

	if (!User::signatureTablet().getHisIdx()) return {};

	std::string xmlBlock =
		"<nhis:patientSignature>"
		"<nhis:device>"
		+ bind("manufacturer", User::signatureTablet().getHisManifacturer())
		+ bind("model", User::signatureTablet().getHisIdx())
		+ "</nhis:device>"
		;

	bool patientIsAdult = patient.isAdult();

	xmlBlock += bind("isPatientSigner", patientIsAdult);

	auto whoIsSigner = patient.firstLastName();

	auto why = std::string("Амбулаторен лист");

	if (!patientIsAdult && patientIsSigner) {
		ModalDialogBuilder::showMessage("Пациентът е непълнолетен. Моля, изберете родител/настойник.");
	}

	if (!patientIsAdult || !patientIsSigner) {

		auto parent = NewDocPresenter("Избор на родител/настойник").open();

		if (!parent) return {};

		whoIsSigner = parent->firstLastName();

		why += " на " + patient.firstLastName();

		xmlBlock += openTag("signer");

		int parentIdType = parent->type == Patient::EU ? 5 : parent->type;

		xmlBlock += bind("identifierType", parentIdType);
		xmlBlock += bind("identifier", parent->id);

		xmlBlock += openTag("name");
		xmlBlock += bind("given", parent->FirstName, true);
		xmlBlock += bind("family", parent->LastName, true);
		xmlBlock += closeTag("name");

		xmlBlock += closeTag("signer");
	}

	PatientSignature signature = User::signatureTablet().getPatientSignature(dentalTreatment, whoIsSigner, why);

	if (signature.signatureObject.empty()) return {};

	xmlBlock += bind("signatureObject", signature.signatureObject);
	xmlBlock += bind("signatureCertificate", signature.signatureCertificate);
	xmlBlock += bind("signature", signature.signature);

	xmlBlock += closeTag("patientSignature");

	return { xmlBlock, signature.bitmap };
}

std::string HisService::bind(const std::string& name, const std::string& value, bool isUserInput)
{
	if (value.empty()) return "";

	auto result = "<nhis:" + name + " value=\"";

	result += isUserInput ? FreeFn::escapeXml(value) : value;

	result += "\" />";

	return result;
}

std::string HisService::bind(const std::string& name, int value, bool ommitZero)
{
	if (!value && ommitZero) return {};

	return bind(name, std::to_string(value));
}

std::string HisService::bind(const std::string& name, bool value)
{
	return bind(name, value ? "true" : "false");
}

#include <TinyXML/tinyxml.h>

std::string HisService::getErrors(const std::string& reply)
{
	TiXmlDocument doc;

	doc.Parse(reply.data(), 0, TIXML_ENCODING_UTF8);

	TiXmlHandle docHandle(&doc);

	auto contentChild = docHandle.
			FirstChild(). //message
			Child(1).	  //contents
			FirstChildElement(). //possible error
			ToElement();

	while (contentChild)
	{
		if (contentChild->ValueStr() == "nhis:error") {

			return
				contentChild->
					FirstChild()->
						NextSiblingElement()->
								Attribute("value");
		}

		contentChild = contentChild->NextSiblingElement();
	}

	return std::string{};

}

bool HisService::getBool(TiXmlElement* parent, const std::string& tag)
{
	auto element = parent->FirstChildElement(std::string{"nhis:"} + tag);

	if (!element || !element->FirstAttribute()) return false;

	return element->FirstAttribute()->ValueStr() == "true";
}

std::string HisService::getString(TiXmlElement* parent, const std::string& tag)
{
	auto element = parent->FirstChildElement(std::string{"nhis:"} + tag);

	if (!element || !element->FirstAttribute()) return "";

	return element->FirstAttribute()->ValueStr();
}

std::string HisService::getFormattedStrName(TiXmlElement* parent, const std::string& tag)
{
	auto toFormat = QString::fromStdString(getString(parent, tag));

	for (size_t i = 0; i < toFormat.size(); i++)
	{
		if(!i) continue;

		if (toFormat[i - 1].isLetter()) {
			toFormat[i] = toFormat[i].toLower();
		}
	}

	return toFormat.toStdString();
}

std::vector<Procedure> HisService::getProceduresFromHis(TiXmlElement* e, bool includeExam)
{
	std::vector<Procedure> procedures;

	//parsing the procedures (brace yourselves)
	for (
		auto procXml = e->FirstChildElement("nhis:dentalProcedure");
		procXml != nullptr;
		procXml = procXml->NextSiblingElement("nhis:dentalProcedure")
		)
	{

		//entered in error
		if (getInt(procXml, "status") == 7) continue;

		Procedure p;

		p.his_index = getInt(procXml, "index");
		p.code = getString(procXml, "code");
		p.date = getString(procXml, "datePerformed");
		p.financingSource = static_cast<FinancingSource>(getInt(procXml, "financingSource"));
		p.notes = getString(procXml, "note");
		p.db_source = Procedure::HIS;

		auto diagnosisXml = procXml->FirstChildElement("nhis:diagnosis");

		if (diagnosisXml) {

			p.diagnosis.icd = diagnosisXml->FirstChildElement("nhis:code")->FirstAttribute()->ValueStr();

			auto note = procXml->FirstChildElement("nhis:diagnosis")->FirstChildElement("nhis:note");

			if (note) {
				p.diagnosis.additional_descr = note->FirstAttribute()->ValueStr();
			}
		}

		if (p.code.type() != ProcedureType::FullExam || includeExam){
			p.HIS_fetched_result = HISHistoryAlgorithms::getHisToothContainer(*procXml);
		}

		procedures.push_back(p);
	}

	return procedures;
}

int HisService::getInt(TiXmlElement* parent, const std::string& tag)
{
	auto element = parent->FirstChildElement(std::string{"nhis:"} + tag);

	if (!element || !element->FirstAttribute()) return 0;

	return element->FirstAttribute()->IntValue();
}

double HisService::getDouble(TiXmlElement* parent, const std::string& tag)
{
	auto element = parent->FirstChildElement(std::string{"nhis:"} + tag);

	if (!element || !element->FirstAttribute()) return 0.0;

	return element->FirstAttribute()->DoubleValue();
}
