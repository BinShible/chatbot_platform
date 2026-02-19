#pragma once
#include <drogon/HttpController.h>

using namespace drogon;

class DynamicRuleController : public HttpController<DynamicRuleController> {
public:
    // Register route twice:
    // 1) direct path (local/dev)
    // 2) same path under /bot (production behind nginx prefix)
    #define ADD_METHOD_BOTH(_method, _path, _verb) \
        ADD_METHOD_TO(DynamicRuleController::_method, _path, _verb); \
        ADD_METHOD_TO(DynamicRuleController::_method, "/bot" _path, _verb)

    METHOD_LIST_BEGIN
        // Dashboard page
        ADD_METHOD_TO(DynamicRuleController::showDashboard, "/bot", Get);
        ADD_METHOD_TO(DynamicRuleController::showDashboard, "/bot/", Get);
        ADD_METHOD_TO(DynamicRuleController::showDashboard, "/admin/dashboard", Get);

        // Web actions (form/json)
        ADD_METHOD_BOTH(webAddRule, "/admin/add", Post);
        ADD_METHOD_BOTH(webDeleteRule, "/admin/delete", Post);
        ADD_METHOD_BOTH(webEditRule, "/admin/edit", Post);

        // API endpoints
        ADD_METHOD_BOTH(getRules, "/api/rules", Get);
        ADD_METHOD_BOTH(addRule, "/api/rules/add", Post);
        ADD_METHOD_BOTH(deleteRule, "/api/rules/delete", Post);
        ADD_METHOD_BOTH(searchRule, "/api/rules/search", Post);
    METHOD_LIST_END
    #undef ADD_METHOD_BOTH

    // Dashboard view
    void showDashboard(const HttpRequestPtr &req,
                       std::function<void(const HttpResponsePtr &)> &&callback);

    void webAddRule(const HttpRequestPtr &req,
                    std::function<void(const HttpResponsePtr &)> &&callback);

    void webEditRule(const HttpRequestPtr &req,
                     std::function<void(const HttpResponsePtr &)> &&callback);

    void webDeleteRule(const HttpRequestPtr &req,
                       std::function<void(const HttpResponsePtr &)> &&callback);

    void getRules(const HttpRequestPtr &req,
                  std::function<void(const HttpResponsePtr &)> &&callback);

    void addRule(const HttpRequestPtr &req,
                 std::function<void(const HttpResponsePtr &)> &&callback);

    void deleteRule(const HttpRequestPtr &req,
                    std::function<void(const HttpResponsePtr &)> &&callback);

    void searchRule(const HttpRequestPtr &req,
                    std::function<void(const HttpResponsePtr &)> &&callback);
};
