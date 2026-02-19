#pragma once
#include <drogon/HttpController.h>
#include <drogon/HttpClient.h>
#include <shared_mutex>
#include <unordered_map>

using namespace drogon;

class FbWebhookController : public drogon::HttpController<FbWebhookController>
{
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(FbWebhookController::verify, "/fb-webhook", Get);
        ADD_METHOD_TO(FbWebhookController::verify, "/bot/fb-webhook", Get);
        
        ADD_METHOD_TO(FbWebhookController::receive, "/fb-webhook", Post);
        ADD_METHOD_TO(FbWebhookController::receive, "/bot/fb-webhook", Post);
    METHOD_LIST_END

    void verify(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback);
    void receive(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback);

    static void loadRulesToCache();

private:
    void sendReply(const std::string &recipientId, const std::string &messageText);
    
    static std::unordered_map<std::string, std::string> rulesCache_;
    static std::shared_mutex cacheMutex_;
};