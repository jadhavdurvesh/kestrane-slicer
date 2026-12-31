#pragma once

#include "ImportedModel.h"

#include <QVector>

class ThreeMfImporter final
{
public:
    // Each 3MF build item becomes a separate mesh instance. Nested component
    // transforms and the build-item transform are applied to that instance.
    static QVector<ImportedModel> loadObjects(
        const QString &filePath,
        QString *errorMessage = nullptr
    );
};
