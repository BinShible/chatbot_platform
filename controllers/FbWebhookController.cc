#include "FbWebhookController.h"
#include "services/DatabaseService.h"
#include "services/QueryProvider.h"
#include <drogon/HttpApp.h>
#include <algorithm>

// تعريف المتغيرات الساكنة (Static Members)
std::unordered_map<std::string, std::string> FbWebhookController::rulesCache_;
std::shared_mutex FbWebhookController::cacheMutex_;

/**
 * دالة تحديث الكاش: تجلب القواعد النشطة من قاعدة البيانات وتخزنها في RAM
 */
void FbWebhookController::loadRulesToCache()
{
    LOG_INFO << "Syncing Database rules with RAM Cache...";
    
    DatabaseService::execute(
        QueryProvider::getActiveRules(), // استعلام يجلب القواعد الفعالة فقط
        CRUD::SELECT,
        [](bool ok, Json::Value res) {
            if (ok && res.isArray()) {
                std::unique_lock<std::shared_mutex> lock(cacheMutex_);
                rulesCache_.clear();
                
                for (const auto &row : res) {
                    std::string k = row["keyword"].asString();
                    // تحويل الكلمة المفتاحية لصيغة صغيرة (lowercase) لتوحيد البحث
                    std::transform(k.begin(), k.end(), k.begin(), ::tolower);
                    rulesCache_[k] = row["reply_text"].asString();
                }
                LOG_INFO << "Cache synchronized! Total active rules: " << rulesCache_.size();
            } else {
                LOG_ERROR << "Failed to load rules from DB to Cache.";
            }
        }
    );
}

/**
 * التحقق من الويب هوك (GET): يطلبه فيسبوك عند الربط لأول مرة
 */
void FbWebhookController::verify(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback)
{
    // سحب التوكن السري من ملف config.json
    auto customConfig = app().getCustomConfig();
    std::string secretToken = customConfig.get("fb_verify_token", "").asString();

    auto params = req->getParameters();
    auto mode = params["hub.mode"];
    auto token = params["hub.verify_token"];
    auto challenge = params["hub.challenge"];

    if (mode == "subscribe" && !secretToken.empty() && token == secretToken) {
        LOG_INFO << "Facebook Webhook verified successfully.";
        auto resp = HttpResponse::newHttpResponse();
        resp->setBody(challenge);
        callback(resp);
    } else {
        LOG_WARN << "Verification failed. Check your fb_verify_token in config.json";
        auto resp = HttpResponse::newHttpResponse();
        resp->setStatusCode(k403Forbidden);
        callback(resp);
    }
}

/**
 * استقبال الرسائل (POST): معالجة الرسائل الواردة والرد عليها
 */
void FbWebhookController::receive(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback)
{
    // 1. إرسال 200 OK فوراً لفيسبوك (إلزامي لتجنب تكرار الطلب)
    auto resp = HttpResponse::newHttpResponse();
    resp->setStatusCode(k200OK);
    callback(resp);

    // 2. تحليل محتوى الـ JSON المستلم
    auto jsonPtr = req->getJsonObject();
    if (!jsonPtr) return;

    const Json::Value &root = *jsonPtr;
    if (root["object"].asString() == "page") {
        for (const auto &entry : root["entry"]) {
            for (const auto &messaging : entry["messaging"]) {
                if (messaging.isMember("message") && messaging["message"].isMember("text")) {
                    
                    std::string senderId = messaging["sender"]["id"].asString();
                    std::string userMsg = messaging["message"]["text"].asString();
                    
                    // تحويل رسالة المستخدم لـ lowercase للمطابقة مع الكاش
                    std::transform(userMsg.begin(), userMsg.end(), userMsg.begin(), ::tolower);

                    // 3. البحث في الذاكرة الحية (O(1) complexity)
                    std::string replyText = "";
                    bool found = false;
                    {
                        std::shared_lock<std::shared_mutex> lock(cacheMutex_);
                        auto it = rulesCache_.find(userMsg);
                        if (it != rulesCache_.end()) {
                            replyText = it->second;
                            found = true;
                        }
                    }

                    // 4. إرسال الرد إذا وجد تطابق
                    if (found) {
                        sendReply(senderId, replyText);
                    } else {
                        LOG_DEBUG << "No rule matches for keyword: " << userMsg;
                    }
                }
            }
        }
    }
}

/**
 * إرسال الرد عبر API فيسبوك
 */
void FbWebhookController::sendReply(const std::string &recipientId, const std::string &messageText)
{
    // سحب توكن الصفحة من ملف config.json
    auto customConfig = app().getCustomConfig();
    std::string accessToken = customConfig.get("fb_page_access_token", "").asString();

    if (accessToken.empty()) {
        LOG_ERROR << "Page Access Token is missing in config.json!";
        return;
    }

    auto client = HttpClient::newHttpClient("https://graph.facebook.com");
    
    Json::Value payload;
    payload["recipient"]["id"] = recipientId;
    payload["message"]["text"] = messageText;
    payload["messaging_type"] = "RESPONSE";

    auto req = HttpRequest::newHttpJsonRequest(payload);
    req->setMethod(drogon::Post);
    req->setPath("/v19.0/me/messages?access_token=" + accessToken);

    client->sendRequest(req, [recipientId](ReqResult result, const HttpResponsePtr &resp) {
        if (result != ReqResult::Ok) {
            LOG_ERROR << "Failed to connect to Facebook API for recipient: " << recipientId;
        } else if (resp->getStatusCode() != k200OK) {
            LOG_ERROR << "Facebook API Error: " << resp->getBody();
        } else {
            LOG_DEBUG << "Message sent successfully to " << recipientId;
        }
    });
}