#pragma once

#include "model/SceneDocument.h"
#include "profiles/ProfileTypes.h"

#include <QVector>
#include <QString>

enum class BuildVolumeState
{
    WithinVolume,
    OutOfBounds,
    UnitsRequired
};

struct BuildVolumeItemResult
{
    QString objectId;
    QString objectName;
    BuildVolumeState state{BuildVolumeState::WithinVolume};
    QString message;
    double boundsMm[6]{};
};

class BuildVolumeValidator final
{
public:
    static QVector<BuildVolumeItemResult> validate(
        const QVector<SceneObject> &objects,
        const PrinterProfile &printer
    );
};
