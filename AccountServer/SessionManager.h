#pragma once

#include <string>
#include <unordered_map>

#include "SessionObject.h"
#include "NetworkEnum.h"


class SessionManager
{
public:
    AccountResult AddSession( const std::string& sessionId,const SessionObject& session);

    AccountResult SessionManager::FindSession(const std::string& sessionId, SessionObject*& targetSession )

    AccountResult RemoveSession(const std::string& sessionId);

private:
    std::unordered_map<std::string, SessionObject> sessions;
};