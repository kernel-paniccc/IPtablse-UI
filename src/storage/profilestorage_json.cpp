#include "profilestorage_json.h"
#include "profile/ruleprofile.h"
#include <QFile>
#include <QSet>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

QByteArray ProfileStorageJson::encode(const QList<ProfileRule>& rules)
{
    // 1. Сериализация: QList<ProfileRule> -> QJsonArray
    QJsonArray array;
    for (const auto& rule : rules) {
        QJsonObject object;
        object["id"]              = rule.id;
        object["chain"]           = rule.chain;
        object["protocol"]        = rule.protocol;
        object["destinationPort"] = rule.destinationPort;
        object["action"]          = rule.action;
        array.append(object);
    }

    const QJsonDocument document(array);
    return document.toJson(QJsonDocument::Indented);
}

bool ProfileStorageJson::save(const QList<ProfileRule>& rules,
                              const QString& filePath,
                              QString* errorMessage)
{
    const QByteArray payload = encode(rules);

    // 2. Атомарная запись через QSaveFile:
    //    сначала пишем во временный файл, commit() делает rename.
    QSaveFile file(filePath);
    if (!file.open(QIODevice::WriteOnly)) {
        if (errorMessage)
            *errorMessage = QString("Не удалось открыть файл для записи: %1")
                                .arg(file.errorString());
        return false;
    }

    if (file.write(payload) != payload.size()) {
        if (errorMessage)
            *errorMessage = QString("Ошибка записи в файл: %1")
                                .arg(file.errorString());
        file.cancelWriting();
        return false;
    }

    if (!file.commit()) {
        if (errorMessage)
            *errorMessage = QString("Не удалось сохранить файл: %1")
                                .arg(file.errorString());
        return false;
    }

    return true;
}
StorageResult ProfileStorageJson::load(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
        return {false, file.errorString(), {}};

    return decode(file.readAll());
}

StorageResult ProfileStorageJson::decode(const QByteArray& data)
{
    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError)
        return {false, error.errorString(), {}};
    if (!document.isArray())
        return {false, "Ожидается массив правил.", {}};

    QList<ProfileRule> rules;
    QSet<int> ids;
    for (const auto& entry : document.array()) {
        const auto object = entry.toObject();
        ProfileRule rule{object["id"].toInt(-1), object["chain"].toString(),
                         object["protocol"].toString(), object["destinationPort"].toInt(),
                         object["action"].toString()};
        QString reason;
        if (rule.id < 1 || ids.contains(rule.id))
            return {false, "Недопустимый или повторяющийся ID.", {}};
        if (!RuleProfile::validateRule(rule, &reason))
            return {false, reason, {}};
        ids.insert(rule.id);
        rules.append(rule);
    }
    return {true, {}, rules};
}
