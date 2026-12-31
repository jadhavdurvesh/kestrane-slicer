#pragma once

#include <QString>
#include <vtkSmartPointer.h>

class vtkPolyData;

// A mesh produced by an import adapter. The mesh is kept separate from
// per-instance placement so multiple 3MF build items can share source geometry.
struct ImportedModel
{
    QString name;
    vtkSmartPointer<vtkPolyData> mesh;
};
