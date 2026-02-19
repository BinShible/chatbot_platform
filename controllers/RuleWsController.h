// controllers/RuleWsController.h
#pragma once
#include <drogon/WebSocketController.h>
#include <mutex>
#include <string>
#include <vector>

using namespace drogon;

class RuleWsController : public drogon::WebSocketController<RuleWsController>
{
public:
    WS_PATH_LIST_BEGIN
        WS_PATH_ADD("/ws/rules");
        WS_PATH_ADD("/bot/ws/rules");
    WS_PATH_LIST_END

    void handleNewConnection(const HttpRequestPtr &req,
                             const WebSocketConnectionPtr &conn) override;

    void handleNewMessage(const WebSocketConnectionPtr &conn,
                          std::string &&message,
                          const WebSocketMessageType &type) override;

    void handleConnectionClosed(const WebSocketConnectionPtr &conn) override;

    // Broadcast to all dashboard clients.
    static void broadcast(const std::string &msg);

  private:
    static std::vector<WebSocketConnectionPtr> clients_;
    static std::mutex clientsMutex_;
};
