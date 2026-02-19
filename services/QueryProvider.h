#pragma once
#include "DatabaseService.h"
#include <json/json.h>
#include <string>
#include <vector>

class QueryProvider {
public:
    static constexpr const char *kRulesTable = "dynamic_rules";

    static QueryPackage getAllRules() {
        return QueryPackage{
            std::string("SELECT * FROM ") + kRulesTable + " ORDER BY id DESC",
            {}
        };
    }

    static QueryPackage prepareInsert(const Json::Value &rule) {
        return QueryPackage{
            std::string("INSERT INTO ") + kRulesTable +
                " (keyword, reply_text, is_active) VALUES ($1, $2, $3) RETURNING id",
            {
                rule.get("keyword", "").asString(),
                rule.get("reply_text", "").asString(),
                rule.get("is_active", true).asBool() ? "true" : "false"
            }
        };
    }

    static QueryPackage prepareUpdate(const Json::Value &rule) {
        return QueryPackage{
            std::string("UPDATE ") + kRulesTable + " SET keyword=$1, reply_text=$2, is_active=$3 WHERE id=$4",
            {
                rule.get("keyword", "").asString(),
                rule.get("reply_text", "").asString(),
                rule.get("is_active", true).asBool() ? "true" : "false",
                rule.get("id", "").asString()
            }
        };
    }

    static QueryPackage deleteRule(const std::string &id) {
        return QueryPackage{
            std::string("DELETE FROM ") + kRulesTable + " WHERE id = $1",
            {id}
        };
    }

    static QueryPackage searchRule(const std::string &msg) {
        return QueryPackage{
            std::string("SELECT * FROM ") + kRulesTable + " WHERE keyword ILIKE $1 ORDER BY id DESC",
            {"%" + msg + "%"}
        };
    }


// داخل class QueryProvider
static QueryPackage getActiveRules() {
    return QueryPackage{
        std::string("SELECT keyword, reply_text FROM ") + kRulesTable + " WHERE is_active = true",
        {}
    };
}

};
