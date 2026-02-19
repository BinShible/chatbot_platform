// main.cc - النسخة المحدثة لربط الذاكرة الحية
#include <drogon/drogon.h>
#include "controllers/FbWebhookController.h" // ضروري لاستدعاء دالة تحميل الكاش

int main() {
    LOG_INFO << "Chatbot Server is initializing...";

    try {
        // 1. إعدادات الأمان والكاش (Post Handling Advice)
        drogon::app().registerPostHandlingAdvice(
            [](const drogon::HttpRequestPtr& req, const drogon::HttpResponsePtr& resp) {
                const auto& path = req->path();

                // تحسين كاش الملفات الثابتة
                if ((path == "/assets/rule-engine.css" || path == "/assets/rule-engine.js" ||
                     path == "/bot/assets/rule-engine.css" || path == "/bot/assets/rule-engine.js") &&
                    resp->getHeader("Cache-Control").empty()) {
                    resp->addHeader("Cache-Control", "public, max-age=86400");
                }

                // إضافة ترويسات الأمان CSP
                if (resp->getHeader("Content-Security-Policy").empty()) {
                    resp->addHeader(
                        "Content-Security-Policy",
                        "default-src 'self'; "
                        "base-uri 'self'; "
                        "frame-ancestors 'none'; "
                        "object-src 'none'; "
                        "style-src 'self' https://cdnjs.cloudflare.com https://cdn.jsdelivr.net; "
                        "script-src 'self' https://cdn.jsdelivr.net; "
                        "font-src 'self' data: https://cdnjs.cloudflare.com; "
                        "img-src 'self' data:; "
                        "connect-src 'self' ws: wss:;"
                    );
                }
            }
        );

        // 2. تحميل الإعدادات
        drogon::app().loadConfigFile("/home/kshble/projects/chatbot_platform/config/config.json");

        // 3. التعديل الأهم: تحميل قواعد البيانات إلى الذاكرة (RAM) قبل بدء استقبال الطلبات
        // نستخدم getLoop()->runInLoop لضمان تشغيل الاستعلام بمجرد جاهزية اتصال قاعدة البيانات
        drogon::app().getLoop()->runInLoop([]() {
            LOG_INFO << "Pre-loading rules into RAM cache for instant replies...";
            FbWebhookController::loadRulesToCache();
        });

        // 4. تشغيل السيرفر
        drogon::app().run();

    } catch (const std::exception& e) {
        LOG_FATAL << "Failed to start server: " << e.what();
        return 1;
    }
    
    return 0;
}