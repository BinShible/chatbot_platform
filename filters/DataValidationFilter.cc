#include "DataValidationFilter.h"
#include <json/json.h>

void DataValidationFilter::doFilter(const drogon::HttpRequestPtr &req,
                                    drogon::FilterCallback &&fcb,
                                    drogon::FilterChainCallback &&fccb)
{
    auto jsonPtr = req->getJsonObject();
    if (!jsonPtr || (*jsonPtr)["keyword"].asString().empty()) {
        auto res = drogon::HttpResponse::newHttpJsonResponse(Json::Value("Missing data"));
        res->setStatusCode(drogon::k400BadRequest);
        fcb(res);
        return;
    }
    fccb();
}
