#pragma once

#include "HisService.h"

#include <functional>

#include "Model/UserStructs.h"

class RegSubstituteService : private HisService
{
    std::function<void()> m_callback;

protected:
    void parseReply(const std::string& reply) override;

public:
    RegSubstituteService() :
        HisService("C013", "/v1/commons/doctor/update-deputization") {}

    bool sendRequest(const Doctor& substitute, const Date& from, const Date& to, decltype(m_callback) callback);
    bool awaitingReply() { return awaiting_reply; }
};
