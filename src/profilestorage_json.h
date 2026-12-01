#pragma once

#include "profilestorage.h"

class ProfileStorageJson final : public ProfileStorage
{
public:
    static QByteArray encode(const QList<ProfileRule>& rules);
    static StorageResult decode(const QByteArray& data);
    bool save(const QList<ProfileRule>& rules,
              const QString& filePath,
              QString* errorMessage = nullptr) override;

    StorageResult load(const QString& filePath) override;
};