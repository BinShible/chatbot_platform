#include "DynamicRuleController.h"
#include "RuleWsController.h"
#include "FbWebhookController.h" // ضروري لاستدعاء تحديث الكاش
#include "services/DatabaseService.h"
#include "services/QueryProvider.h"
#include <drogon/drogon.h>
#include <json/json.h>
#include <iostream>

using namespace drogon;

namespace
{
    // دالة مساعدة لبناء بيانات القاعدة من الطلب (JSON أو Form)
    Json::Value buildRulePayload(const HttpRequestPtr &req, bool requireId)
    {
        if (auto json = req->getJsonObject())
        {
            Json::Value payload = *json;
            if (payload.isMember("reply") && !payload.isMember("reply_text"))
            {
                payload["reply_text"] = payload["reply"];
            }
            if (!payload.isMember("is_active"))
            {
                payload["is_active"] = true;
            }
            return payload;
        }

        Json::Value payload;
        const auto keyword = req->getParameter("keyword");
        const auto reply = req->getParameter("reply");
        const auto replyText = req->getParameter("reply_text");
        const auto isActive = req->getParameter("is_active");

        if (!keyword.empty()) { payload["keyword"] = keyword; }
        if (!replyText.empty()) { payload["reply_text"] = replyText; }
        else if (!reply.empty()) { payload["reply_text"] = reply; }
        
        payload["is_active"] = (isActive.empty() || isActive == "1" || isActive == "true");

        if (requireId)
        {
            const auto id = req->getParameter("id");
            if (!id.empty()) { payload["id"] = id; }
        }

        return payload;
    }

    // دالة لتنظيف البيانات قبل إرسالها للعرض (الحماية من XSS)
    Json::Value sanitizeRulesForView(const Json::Value &rules)
    {
        if (!rules.isArray()) { return Json::Value(Json::arrayValue); }

        Json::Value out(Json::arrayValue);
        for (const auto &rule : rules)
        {
            Json::Value item = rule;
            if (item.isObject())
            {
                for (const auto &key : item.getMemberNames())
                {
                    if (item[key].isString())
                    {
                        item[key] = HttpViewData::htmlTranslate(item[key].asString());
                    }
                }
            }
            out.append(std::move(item));
        }
        return out;
    }

    // إرسال تنبيه عبر WebSocket وتحديث ذاكرة الرد التلقائي
    void notifyRulesUpdated(const std::string &op)
    {
        // 1. تحديث لوحة التحكم (الواجهة الأمامية) عبر WebSocket
        Json::Value event;
        event["type"] = "rules_updated";
        event["op"] = op;
        Json::StreamWriterBuilder writer;
        RuleWsController::broadcast(Json::writeString(writer, event));

        // 2. التحديث الجوهري: إعادة تحميل القواعد في الذاكرة الحية (RAM) للرد الفوري
        // هذا يضمن أن البوت سيعمل بالبيانات الجديدة فوراً دون إعادة تشغيل
        FbWebhookController::loadRulesToCache();
        
        LOG_TRACE << "Rules updated operation: " << op << ". Cache synced.";
    }
} // namespace

void DynamicRuleController::showDashboard(
    const HttpRequestPtr &,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    DatabaseService::execute(
        QueryProvider::getAllRules(),
        CRUD::SELECT,
        [callback = std::move(callback)](bool ok, Json::Value res)
        {
            HttpViewData data;
            data["rules"] = ok ? sanitizeRulesForView(res) : Json::Value(Json::arrayValue);
            auto resp = HttpResponse::newHttpViewResponse("RuleEngine", data);
            callback(resp);
        });
}

void DynamicRuleController::webAddRule(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    auto payload = buildRulePayload(req, false);
    if (payload.get("keyword", "").asString().empty() ||
        payload.get("reply_text", "").asString().empty())
    {
        Json::Value error;
        error["error"] = "بيانات غير صالحة";
        callback(HttpResponse::newHttpJsonResponse(error));
        return;
    }

    DatabaseService::execute(
        QueryProvider::prepareInsert(payload),
        CRUD::INSERT,
        [callback = std::move(callback)](bool ok, Json::Value res)
        {
            if (ok) { notifyRulesUpdated("add"); }
            callback(HttpResponse::newHttpJsonResponse(res));
        });
}

void DynamicRuleController::webEditRule(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    auto payload = buildRulePayload(req, true);
    if (payload.get("id", "").asString().empty() ||
        payload.get("keyword", "").asString().empty() ||
        payload.get("reply_text", "").asString().empty())
    {
        Json::Value error;
        error["error"] = "بيانات غير صالحة";
        callback(HttpResponse::newHttpJsonResponse(error));
        return;
    }

    DatabaseService::execute(
        QueryProvider::prepareUpdate(payload),
        CRUD::UPDATE,
        [callback = std::move(callback)](bool ok, Json::Value res)
        {
            if (ok) { notifyRulesUpdated("edit"); }
            callback(HttpResponse::newHttpJsonResponse(res));
        });
}

void DynamicRuleController::webDeleteRule(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    std::string id = req->getParameter("id");
    DatabaseService::execute(
        QueryProvider::deleteRule(id),
        CRUD::DELETE,
        [callback = std::move(callback)](bool ok, Json::Value res)
        {
            if (ok) { notifyRulesUpdated("delete"); }
            callback(HttpResponse::newHttpJsonResponse(res));
        });
}

void DynamicRuleController::getRules(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    DatabaseService::execute(
        QueryProvider::getAllRules(),
        CRUD::SELECT,
        [callback = std::move(callback)](bool ok, Json::Value res)
        {
            callback(HttpResponse::newHttpJsonResponse(res));
        });
}

void DynamicRuleController::addRule(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    webAddRule(req, std::move(callback));
}

void DynamicRuleController::deleteRule(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    webDeleteRule(req, std::move(callback));
}

void DynamicRuleController::searchRule(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    auto msg = req->getParameter("msg");
    if (msg.empty())
    {
        if (auto json = req->getJsonObject(); json && json->isMember("msg"))
        {
            msg = (*json)["msg"].asString();
        }
    }

    if (msg.empty())
    {
        Json::Value out;
        out["status"] = "not_found";
        out["text"] = "لم أجد رداً.";
        callback(HttpResponse::newHttpJsonResponse(out));
        return;
    }

    DatabaseService::execute(
        QueryProvider::searchRule(msg),
        CRUD::SELECT,
        [callback = std::move(callback)](bool ok, Json::Value res)
        {
            Json::Value out;
            out["status"] = (ok && !res.empty()) ? "found" : "not_found";
            out["text"] = (ok && !res.empty()) ? res[0]["reply_text"] : "لم أجد رداً.";
            callback(HttpResponse::newHttpJsonResponse(out));
        });
}