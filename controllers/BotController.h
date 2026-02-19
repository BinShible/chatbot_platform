#pragma once
#include <drogon/HttpController.h>

class BotController : public drogon::HttpController<BotController> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(BotController::onMessage, "/bot/message", drogon::Post);
    METHOD_LIST_END

    // استخدام Task لتمكين co_await
    drogon::Task<drogon::HttpResponsePtr> onMessage(drogon::HttpRequestPtr req);
};
