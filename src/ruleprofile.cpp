#include "ruleprofile.h"
#include <algorithm>
#include <limits>
#include <QSet>
#include <QStringList>

// Добавление правила с уникальным идентификатором
bool RuleProfile::addRule(ProfileRule& rule, QString* errorMessage)
{
    if (!validateRule(rule, errorMessage)) {
        return false;
    }

    // Присваиваем уникальный ID и увеличиваем счетчик
    if (nextId_ >= std::numeric_limits<int>::max()) {
        if (errorMessage) *errorMessage = "Исчерпаны ID правил.";
        return false;
    }
    rule.id = static_cast<int>(nextId_++);
    rules_.push_back(rule);
    return true;
}

// Вспомогательный метод для получения правила по ID
std::optional<ProfileRule> RuleProfile::getRuleById(int id) const
{
    for (const auto& rule : rules_) {
        if (rule.id == id) {
            return rule;
        }
    }
    return std::nullopt;
}

bool RuleProfile::updateRule(const ProfileRule& rule, QString* errorMessage)
{
    if (!validateRule(rule, errorMessage)) return false;
    for (auto& r : rules_) {
        if (r.id == rule.id) { r = rule; return true; }
    }
    if (errorMessage) *errorMessage = "Правило с ID " + QString::number(rule.id) + " не найдено.";
    return false;
}

bool RuleProfile::removeRule(int id, QString* errorMessage)
{
    const auto it = std::find_if(rules_.begin(), rules_.end(),
        [id](const ProfileRule& r) { return r.id == id; });
    if (it == rules_.end()) {
        if (errorMessage) *errorMessage = "Правило с ID " + QString::number(id) + " не найдено.";
        return false;
    }
    rules_.erase(it);
    return true;
}

bool RuleProfile::validateRule(const ProfileRule& rule, QString* errorMessage)
{
    if (!QStringList{"INPUT","OUTPUT","FORWARD"}.contains(rule.chain)) {
        if (errorMessage) *errorMessage = "Цепочка: INPUT, OUTPUT или FORWARD.";
        return false;
    }
    const QString proto = rule.protocol.toUpper();
    if (proto != "TCP" && proto != "UDP") {
        if (errorMessage) *errorMessage = "Протокол: TCP или UDP.";
        return false;
    }
    if (rule.destinationPort < 1 || rule.destinationPort > 65535) {
        if (errorMessage) *errorMessage = "Порт: 1–65535.";
        return false;
    }
    if (!QStringList{"ACCEPT","DROP"}.contains(rule.action)) {
        if (errorMessage) *errorMessage = "Действие: ACCEPT или DROP.";
        return false;
    }
    return true;
}

std::vector<ProfileRule> RuleProfile::filterByProtocol(const QString& proto) const {
    std::vector<ProfileRule> out;
    std::copy_if(rules_.begin(), rules_.end(), std::back_inserter(out),
        [&](const ProfileRule& r){ return r.protocol.compare(proto, Qt::CaseInsensitive) == 0; });
    return out;
}
std::vector<ProfileRule> RuleProfile::filterByPort(int port) const {
    std::vector<ProfileRule> out;
    std::copy_if(rules_.begin(), rules_.end(), std::back_inserter(out),
        [port](const ProfileRule& r){ return r.destinationPort == port; });
    return out;
}
bool RuleProfile::replaceRules(const QList<ProfileRule>& rules, QString* errorMessage)
{
    QSet<int> ids;
    int highest = 0;
    for (const auto& rule : rules) {
        if (!validateRule(rule, errorMessage)) return false;
        if (rule.id <= 0 || rule.id == std::numeric_limits<int>::max() || ids.contains(rule.id)) {
            if (errorMessage) *errorMessage = "Недопустимый ID правила.";
            return false;
        }
        ids.insert(rule.id);
        highest = std::max(highest, rule.id);
    }
    rules_.assign(rules.begin(), rules.end());
    nextId_ = qint64(highest) + 1;
    return true;
}
