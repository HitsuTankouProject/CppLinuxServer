
#include "SessionManager.h"

// Add a new session
AccountResult SessionManager::AddSession( const std::string& sessionId,const SessionObject& session)
{
    if (sessionId.empty()) return AccountResult::InvalidSession;

    auto [iterator, inserted] = sessions.emplace(sessionId, session);

    if (!inserted) return AccountResult::SessionAlreadyExists;

    return AccountResult::Success;
}

// Find a session by SessionId
AccountResult SessionManager::FindSession(const std::string& sessionId, SessionObject*& targetSession)
{
    targetSession = nullptr;

    auto iterator = sessions.find(sessionId);
    if (iterator == sessions.end()) return AccountResult::SessionNotFound;

    targetSession = iterator->second;
    return AccountResult::Success;
}

// Remove an existing session
AccountResult SessionManager::RemoveSession( const std::string& sessionId)
{
    const std::size_t removedCount = sessions.erase(sessionId);

    if (removedCount == 0) return AccountResult::SessionNotFound;

    return AccountResult::Success;
}
