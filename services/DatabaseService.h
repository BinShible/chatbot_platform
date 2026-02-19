#pragma once
#include <drogon/drogon.h>
#include <json/json.h>
#include <vector>
#include <string>
#include <functional>
#include <memory>

enum class CRUD { SELECT, INSERT, UPDATE, DELETE };

struct QueryPackage {
    std::string sql;
    std::vector<std::string> params;
};

class DatabaseService {
public:
    static void execute(QueryPackage pkg, 
                        CRUD op, 
                        std::function<void(bool success, Json::Value result)> &&callback) 
    {
        try {
            auto db = drogon::app().getDbClient();
            if (!db) {
                LOG_ERROR << "Database connection is not available";
                Json::Value err;
                err["error"] = "Database connection error";
                callback(false, err);
                return;
            }

            auto cbPtr = std::make_shared<std::function<void(bool, Json::Value)>>(
                std::move(callback)
            );

            auto handler = [op, cbPtr](const drogon::orm::Result &r) {
                Json::Value out;
                try {
                    if (op == CRUD::SELECT) {
                        out = Json::Value(Json::arrayValue);
                        for (const auto &row : r) {
                            Json::Value item;
                            for (size_t i = 0; i < r.columns(); ++i) {
                                std::string colName = r.columnName(i);
                                if (!row[i].isNull()) {
                                    item[colName] = row[i].as<std::string>();
                                } else {
                                    item[colName] = Json::nullValue;
                                }
                            }
                            out.append(item);
                        }
                    } else {
                        out["affected_rows"] = static_cast<Json::UInt64>(r.affectedRows());
                        out["status"] = "success";
                        
                        // إرجاع الـ ID في حالة الإضافة
                        if (op == CRUD::INSERT && !r.empty()) {
                            out["id"] = r[0][0].as<std::string>();
                        }
                    }
                    (*cbPtr)(true, std::move(out));
                } catch (const std::exception &e) {
                    LOG_ERROR << "Error processing result: " << e.what();
                    Json::Value err;
                    err["error"] = std::string("Processing error: ") + e.what();
                    (*cbPtr)(false, err);
                }
            };

            auto errorHandler = [cbPtr](const drogon::orm::DrogonDbException &e) {
                LOG_ERROR << "Database error: " << e.base().what();
                Json::Value err;
                err["error"] = std::string("Database error: ") + e.base().what();
                (*cbPtr)(false, err);
            };

            // تنفيذ الاستعلام مع المعلمات
            if (pkg.params.empty()) {
                db->execSqlAsync(pkg.sql, handler, errorHandler);
            } else if (pkg.params.size() == 1) {
                db->execSqlAsync(pkg.sql, handler, errorHandler, pkg.params[0]);
            } else if (pkg.params.size() == 2) {
                db->execSqlAsync(pkg.sql, handler, errorHandler, 
                               pkg.params[0], pkg.params[1]);
            } else if (pkg.params.size() == 3) {
                db->execSqlAsync(pkg.sql, handler, errorHandler,
                               pkg.params[0], pkg.params[1], pkg.params[2]);
            } else {
                LOG_ERROR << "Too many parameters for query";
                Json::Value err;
                err["error"] = "Too many parameters";
                (*cbPtr)(false, err);
            }
        } catch (const std::exception &e) {
            LOG_ERROR << "Error in DatabaseService::execute: " << e.what();
            Json::Value err;
            err["error"] = std::string("Service error: ") + e.what();
            callback(false, err);
        }
    }
};