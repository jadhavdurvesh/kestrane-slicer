#pragma once

#include <QString>
#include <vtkSmartPointer.h>

class vtkPolyData;

struct ImportedModel
{
    QString name;
    QString dimensionUnit{"model units"};
    // Zero means unknown/unset. STL does not carry reliable physical units.
    double unitToMillimetres{0.0};
    vtkSmartPointer<vtkPolyData> mesh;
};
