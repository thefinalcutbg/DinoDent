#include "RegSubstituteService.h"
#include "View/ModalDialogBuilder.h"
#include "Model/User.h"

void RegSubstituteService::parseReply(const std::string &reply)
{
    if (reply.empty()) {
        m_callback = nullptr;
        return;
    }

    auto errors = getErrors(reply);

    if (errors.size()) {

        ModalDialogBuilder::showError(errors);
        m_callback = nullptr;
        return;
    }

    m_callback();

    m_callback = nullptr;
}

bool RegSubstituteService::sendRequest(const Doctor &substitute, const Date &from, const Date &to, decltype(m_callback) callback)
{
    m_callback = callback;

    std::string contents;

    contents += bind("pmi", User::doctor().LPK);
    contents += bind("pmiDeputy", substitute.LPK);
    contents += HisService::getQualificationElement(true);
    contents += bind("role", 2);
    contents += bind("practiceNumber", User::practice().rziCode);
    contents += "<nhis:period>";
    contents += bind("startDate", from.to8601());
    contents += bind("endDate", to.to8601());
    contents += bind("include", true);
    contents += "</nhis:period>";

    bool success = sendRequestToHis(contents);

    if(!success){
        m_callback = nullptr;
    }

    return success;
}
