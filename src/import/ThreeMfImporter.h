#pragma once

#include <QString>
#include <vtkSmartPointer.h>

class vtkPolyData;

// Converts a 3MF package into a single world-space triangle mesh for the
// current viewport. The importer follows build items and recursively expands
// component objects, applying their transforms and converting model units to mm.
class ThreeMfImporter final
{
public:
    static vtkSmartPointer<vtkPolyData> load(
        const QString &filePath,
        QString *errorMessage = nullptr
    );
};
