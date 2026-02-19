// controllers/RuleWsController.cc
#include "RuleWsController.h"
#include <algorithm>

std::vector<drogon::WebSocketConnectionPtr> RuleWsController::clients_;
std::mutex RuleWsController::clientsMutex_;

void RuleWsController::handleNewConnection(const HttpRequestPtr &,
                                           const WebSocketConnectionPtr &conn)
{
    std::lock_guard<std::mutex> lock(clientsMutex_);
    clients_.push_back(conn);
}

void RuleWsController::handleNewMessage(const WebSocketConnectionPtr &conn,
                                        std::string &&message,
                                        const WebSocketMessageType &type)
{
    (void)conn;
    (void)message;
    (void)type;
    // Dashboard is server-driven for updates; no client message handling needed.
}

void RuleWsController::handleConnectionClosed(const WebSocketConnectionPtr &conn)
{
    std::lock_guard<std::mutex> lock(clientsMutex_);
    clients_.erase(std::remove(clients_.begin(), clients_.end(), conn), clients_.end());
}

void RuleWsController::broadcast(const std::string &msg)
{
    std::lock_guard<std::mutex> lock(clientsMutex_);
    for (const auto &c : clients_)
    {
        if (c && c->connected())
        {
            c->send(msg);
        }
    }
}
