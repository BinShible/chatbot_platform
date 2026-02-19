#pragma once
#include <drogon/HttpFilter.h>

class DataValidationFilter : public drogon::HttpFilter<DataValidationFilter, false> // لاحظ الـ false هنا
{
public:
    DataValidationFilter() {}
    
    // تعريف الدالة فقط (للحفاظ على التنظيم)
    void doFilter(const drogon::HttpRequestPtr &req,
                  drogon::FilterCallback &&fcb,
                  drogon::FilterChainCallback &&fccb) override;

    // إخبار دروجون صراحة بعدم الإنشاء التلقائي
    static constexpr bool isAutoCreation = false; 
};
