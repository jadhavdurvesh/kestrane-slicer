#include "ProfileCatalog.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
QJsonObject toJson(const PrinterProfile &profile)
{
    return {
        {"id", profile.id},
        {"name", profile.name},
        {"manufacturer", profile.manufacturer},
        {"bedWidthMm", profile.bedWidthMm},
        {"bedDepthMm", profile.bedDepthMm},
        {"maxHeightMm", profile.maxHeightMm},
        {"nozzleDiameterMm", profile.nozzleDiameterMm}
    };
}

QJsonObject toJson(const FilamentProfile &profile)
{
    return {
        {"id", profile.id},
        {"name", profile.name},
        {"material", profile.material},
        {"diameterMm", profile.diameterMm},
        {"nozzleTemperatureC", profile.nozzleTemperatureC},
        {"bedTemperatureC", profile.bedTemperatureC},
        {"coolingFanPercent", profile.coolingFanPercent}
    };
}

QJsonObject toJson(const ProcessProfile &profile)
{
    return {
        {"id", profile.id},
        {"name", profile.name},
        {"layerHeightMm", profile.layerHeightMm},
        {"firstLayerHeightMm", profile.firstLayerHeightMm},
        {"wallCount", profile.wallCount},
        {"infillPercent", profile.infillPercent},
        {"printSpeedMmPerSecond", profile.printSpeedMmPerSecond}
    };
}

bool isFinitePositive(double value)
{
    return std::isfinite(value) && value > 0.0;
}

bool hasText(const QString &value)
{
    return !value.trimmed().isEmpty();
}

bool valid(const PrinterProfile &p)
{
    return hasText(p.id) && hasText(p.name) &&
           isFinitePositive(p.bedWidthMm) &&
           isFinitePositive(p.bedDepthMm) &&
           isFinitePositive(p.maxHeightMm) &&
           isFinitePositive(p.nozzleDiameterMm) &&
           p.bedWidthMm <= 5000.0 && p.bedDepthMm <= 5000.0 &&
           p.maxHeightMm <= 5000.0 && p.nozzleDiameterMm <= 5.0;
}

bool valid(const FilamentProfile &p)
{
    return hasText(p.id) && hasText(p.name) && hasText(p.material) &&
           isFinitePositive(p.diameterMm) && p.diameterMm <= 5.0 &&
           p.nozzleTemperatureC >= 0 && p.nozzleTemperatureC <= 500 &&
           p.bedTemperatureC >= 0 && p.bedTemperatureC <= 200 &&
           p.coolingFanPercent >= 0 && p.coolingFanPercent <= 100;
}

bool valid(const ProcessProfile &p)
{
    return hasText(p.id) && hasText(p.name) &&
           isFinitePositive(p.layerHeightMm) &&
           isFinitePositive(p.firstLayerHeightMm) &&
           p.layerHeightMm <= 2.0 && p.firstLayerHeightMm <= 2.0 &&
           p.wallCount >= 1 && p.wallCount <= 20 &&
           p.infillPercent >= 0 && p.infillPercent <= 100 &&
           isFinitePositive(p.printSpeedMmPerSecond) &&
           p.printSpeedMmPerSecond <= 1000.0;
}

PrinterProfile printerFromJson(const QJsonObject &o)
{
    PrinterProfile p;
    p.id = o.value("id").toString();
    p.name = o.value("name").toString();
    p.manufacturer = o.value("manufacturer").toString("Generic");
    p.bedWidthMm = o.value("bedWidthMm").toDouble();
    p.bedDepthMm = o.value("bedDepthMm").toDouble();
    p.maxHeightMm = o.value("maxHeightMm").toDouble();
    p.nozzleDiameterMm = o.value("nozzleDiameterMm").toDouble();
    return p;
}

FilamentProfile filamentFromJson(const QJsonObject &o)
{
    FilamentProfile p;
    p.id = o.value("id").toString();
    p.name = o.value("name").toString();
    p.material = o.value("material").toString();
    p.diameterMm = o.value("diameterMm").toDouble();
    p.nozzleTemperatureC = o.value("nozzleTemperatureC").toInt(-1);
    p.bedTemperatureC = o.value("bedTemperatureC").toInt(-1);
    p.coolingFanPercent = o.value("coolingFanPercent").toInt(-1);
    return p;
}

ProcessProfile processFromJson(const QJsonObject &o)
{
    ProcessProfile p;
    p.id = o.value("id").toString();
    p.name = o.value("name").toString();
    p.layerHeightMm = o.value("layerHeightMm").toDouble();
    p.firstLayerHeightMm = o.value("firstLayerHeightMm").toDouble();
    p.wallCount = o.value("wallCount").toInt(-1);
    p.infillPercent = o.value("infillPercent").toInt(-1);
    p.printSpeedMmPerSecond = o.value("printSpeedMmPerSecond").toDouble();
    return p;
}

template<typename T>
bool containsId(const QVector<T> &items, const QString &id)
{
    return std::any_of(items.cbegin(), items.cend(), [&id](const T &item) {
        return item.id == id;
    });
}
}

ProfileCatalog::ProfileCatalog(QString storageFile)
    : storageFile_(std::move(storageFile))
{
    if (storageFile_.isEmpty()) {
        const QString root = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
        storageFile_ = QDir(root).filePath("profiles/profile-library.json");
    }
    installBuiltInProfiles();
}

void ProfileCatalog::installBuiltInProfiles()
{
    printers_ = {
        {"generic-fdm-220", "Generic FDM 220 × 220 × 250", "Generic", 220.0, 220.0, 250.0, 0.4},
        {"generic-fdm-300", "Generic FDM 300 × 300 × 400", "Generic", 300.0, 300.0, 400.0, 0.4}
    };

    filaments_ = {
        {"generic-pla-175", "Generic PLA 1.75 mm", "PLA", 1.75, 205, 55, 100},
        {"generic-petg-175", "Generic PETG 1.75 mm", "PETG", 1.75, 240, 75, 40},
        {"generic-abs-175", "Generic ABS 1.75 mm", "ABS", 1.75, 250, 100, 20}
    };

    processes_ = {
        {"standard-020", "Standard · 0.20 mm", 0.2, 0.24, 2, 15, 50.0},
        {"fine-012", "Fine · 0.12 mm", 0.12, 0.2, 3, 20, 40.0},
        {"draft-028", "Draft · 0.28 mm", 0.28, 0.3, 2, 10, 60.0}
    };

    selectedPrinterId_ = printers_.first().id;
    selectedFilamentId_ = filaments_.first().id;
    selectedProcessId_ = processes_.first().id;
}

bool ProfileCatalog::load(QString *errorMessage)
{
    QFile file(storageFile_);
    if (!file.exists()) {
        if (!save(errorMessage))
            return false;
        return true;
    }

    if (!file.open(QIODevice::ReadOnly)) {
        if (errorMessage != nullptr)
            *errorMessage = QString("Could not read profile library: %1").arg(file.errorString());
        return false;
    }

    const QByteArray document = file.readAll();
    file.close();

    if (!loadDocument(document, errorMessage))
        return false;

    return true;
}

bool ProfileCatalog::loadDocument(const QByteArray &document, QString *errorMessage)
{
    QJsonParseError parseError;
    const QJsonDocument json = QJsonDocument::fromJson(document, &parseError);
    if (parseError.error != QJsonParseError::NoError || !json.isObject()) {
        if (errorMessage != nullptr)
            *errorMessage = QString("Profile library JSON is invalid: %1").arg(parseError.errorString());
        return false;
    }

    const QJsonObject root = json.object();
    if (root.value("schemaVersion").toInt(-1) != 1) {
        if (errorMessage != nullptr)
            *errorMessage = "The profile library schema version is not supported.";
        return false;
    }

    QVector<PrinterProfile> printers;
    QVector<FilamentProfile> filaments;
    QVector<ProcessProfile> processes;

    const QJsonArray printerArray = root.value("printers").toArray();
    const QJsonArray filamentArray = root.value("filaments").toArray();
    const QJsonArray processArray = root.value("processes").toArray();

    for (const QJsonValue &value : printerArray) {
        if (!value.isObject()) {
            if (errorMessage != nullptr) *errorMessage = "A printer profile entry is not an object.";
            return false;
        }
        const auto profile = printerFromJson(value.toObject());
        if (!valid(profile) || containsId(printers, profile.id)) {
            if (errorMessage != nullptr) *errorMessage = "A printer profile has invalid or duplicate fields.";
            return false;
        }
        printers.push_back(profile);
    }

    for (const QJsonValue &value : filamentArray) {
        if (!value.isObject()) {
            if (errorMessage != nullptr) *errorMessage = "A filament profile entry is not an object.";
            return false;
        }
        const auto profile = filamentFromJson(value.toObject());
        if (!valid(profile) || containsId(filaments, profile.id)) {
            if (errorMessage != nullptr) *errorMessage = "A filament profile has invalid or duplicate fields.";
            return false;
        }
        filaments.push_back(profile);
    }

    for (const QJsonValue &value : processArray) {
        if (!value.isObject()) {
            if (errorMessage != nullptr) *errorMessage = "A process profile entry is not an object.";
            return false;
        }
        const auto profile = processFromJson(value.toObject());
        if (!valid(profile) || containsId(processes, profile.id)) {
            if (errorMessage != nullptr) *errorMessage = "A process profile has invalid or duplicate fields.";
            return false;
        }
        processes.push_back(profile);
    }

    if (printers.isEmpty() || filaments.isEmpty() || processes.isEmpty()) {
        if (errorMessage != nullptr)
            *errorMessage = "The profile library must contain at least one printer, filament and process profile.";
        return false;
    }

    const QJsonObject selected = root.value("selected").toObject();
    const QString selectedPrinter = selected.value("printer").toString();
    const QString selectedFilament = selected.value("filament").toString();
    const QString selectedProcess = selected.value("process").toString();

    printers_ = printers;
    filaments_ = filaments;
    processes_ = processes;

    selectedPrinterId_ = containsId(printers_, selectedPrinter) ? selectedPrinter : printers_.first().id;
    selectedFilamentId_ = containsId(filaments_, selectedFilament) ? selectedFilament : filaments_.first().id;
    selectedProcessId_ = containsId(processes_, selectedProcess) ? selectedProcess : processes_.first().id;

    return true;
}

QByteArray ProfileCatalog::serialize() const
{
    QJsonArray printers;
    QJsonArray filaments;
    QJsonArray processes;

    for (const auto &profile : printers_) printers.push_back(toJson(profile));
    for (const auto &profile : filaments_) filaments.push_back(toJson(profile));
    for (const auto &profile : processes_) processes.push_back(toJson(profile));

    QJsonObject selected{
        {"printer", selectedPrinterId_},
        {"filament", selectedFilamentId_},
        {"process", selectedProcessId_}
    };

    QJsonObject root{
        {"schemaVersion", 1},
        {"printers", printers},
        {"filaments", filaments},
        {"processes", processes},
        {"selected", selected}
    };
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

bool ProfileCatalog::save(QString *errorMessage) const
{
    const QFileInfo info(storageFile_);
    if (!QDir().mkpath(info.absolutePath())) {
        if (errorMessage != nullptr)
            *errorMessage = "Could not create the profile library directory.";
        return false;
    }

    QSaveFile file(storageFile_);
    if (!file.open(QIODevice::WriteOnly)) {
        if (errorMessage != nullptr)
            *errorMessage = QString("Could not write profile library: %1").arg(file.errorString());
        return false;
    }

    const QByteArray bytes = serialize();
    if (file.write(bytes) != bytes.size() || !file.commit()) {
        if (errorMessage != nullptr)
            *errorMessage = QString("Could not save profile library: %1").arg(file.errorString());
        return false;
    }
    return true;
}

const QVector<PrinterProfile> &ProfileCatalog::printers() const { return printers_; }
const QVector<FilamentProfile> &ProfileCatalog::filaments() const { return filaments_; }
const QVector<ProcessProfile> &ProfileCatalog::processes() const { return processes_; }

const PrinterProfile *ProfileCatalog::selectedPrinter() const
{
    for (const auto &p : printers_) if (p.id == selectedPrinterId_) return &p;
    return nullptr;
}

const FilamentProfile *ProfileCatalog::selectedFilament() const
{
    for (const auto &p : filaments_) if (p.id == selectedFilamentId_) return &p;
    return nullptr;
}

const ProcessProfile *ProfileCatalog::selectedProcess() const
{
    for (const auto &p : processes_) if (p.id == selectedProcessId_) return &p;
    return nullptr;
}

bool ProfileCatalog::selectPrinter(const QString &id)
{
    if (!containsId(printers_, id)) return false;
    const QString previous = selectedPrinterId_;
    selectedPrinterId_ = id;
    if (save()) return true;
    selectedPrinterId_ = previous;
    return false;
}

bool ProfileCatalog::selectFilament(const QString &id)
{
    if (!containsId(filaments_, id)) return false;
    const QString previous = selectedFilamentId_;
    selectedFilamentId_ = id;
    if (save()) return true;
    selectedFilamentId_ = previous;
    return false;
}

bool ProfileCatalog::selectProcess(const QString &id)
{
    if (!containsId(processes_, id)) return false;
    const QString previous = selectedProcessId_;
    selectedProcessId_ = id;
    if (save()) return true;
    selectedProcessId_ = previous;
    return false;
}

bool ProfileCatalog::upsertPrinter(const PrinterProfile &profile)
{
    if (!valid(profile)) return false;
    const auto previous = printers_;
    bool found = false;
    for (auto &item : printers_) {
        if (item.id == profile.id) {
            item = profile;
            found = true;
            break;
        }
    }
    if (!found)
        printers_.push_back(profile);
    if (save()) return true;
    printers_ = previous;
    return false;
}

bool ProfileCatalog::upsertFilament(const FilamentProfile &profile)
{
    if (!valid(profile)) return false;
    const auto previous = filaments_;
    bool found = false;
    for (auto &item : filaments_) {
        if (item.id == profile.id) {
            item = profile;
            found = true;
            break;
        }
    }
    if (!found)
        filaments_.push_back(profile);
    if (save()) return true;
    filaments_ = previous;
    return false;
}

bool ProfileCatalog::upsertProcess(const ProcessProfile &profile)
{
    if (!valid(profile)) return false;
    const auto previous = processes_;
    bool found = false;
    for (auto &item : processes_) {
        if (item.id == profile.id) {
            item = profile;
            found = true;
            break;
        }
    }
    if (!found)
        processes_.push_back(profile);
    if (save()) return true;
    processes_ = previous;
    return false;
}

bool ProfileCatalog::removePrinter(const QString &id)
{
    if (printers_.size() <= 1 || !containsId(printers_, id))
        return false;
    const auto previous = printers_;
    const QString previousSelected = selectedPrinterId_;
    printers_.erase(std::remove_if(printers_.begin(), printers_.end(),
        [&id](const PrinterProfile &p) { return p.id == id; }), printers_.end());
    if (selectedPrinterId_ == id)
        selectedPrinterId_ = printers_.first().id;
    if (save()) return true;
    printers_ = previous;
    selectedPrinterId_ = previousSelected;
    return false;
}

bool ProfileCatalog::removeFilament(const QString &id)
{
    if (filaments_.size() <= 1 || !containsId(filaments_, id))
        return false;
    const auto previous = filaments_;
    const QString previousSelected = selectedFilamentId_;
    filaments_.erase(std::remove_if(filaments_.begin(), filaments_.end(),
        [&id](const FilamentProfile &p) { return p.id == id; }), filaments_.end());
    if (selectedFilamentId_ == id)
        selectedFilamentId_ = filaments_.first().id;
    if (save()) return true;
    filaments_ = previous;
    selectedFilamentId_ = previousSelected;
    return false;
}

bool ProfileCatalog::removeProcess(const QString &id)
{
    if (processes_.size() <= 1 || !containsId(processes_, id))
        return false;
    const auto previous = processes_;
    const QString previousSelected = selectedProcessId_;
    processes_.erase(std::remove_if(processes_.begin(), processes_.end(),
        [&id](const ProcessProfile &p) { return p.id == id; }), processes_.end());
    if (selectedProcessId_ == id)
        selectedProcessId_ = processes_.first().id;
    if (save()) return true;
    processes_ = previous;
    selectedProcessId_ = previousSelected;
    return false;
}

QString ProfileCatalog::storageFilePath() const { return storageFile_; }
