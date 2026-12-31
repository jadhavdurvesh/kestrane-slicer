#pragma once

#include "ProfileTypes.h"

#include <QVector>
#include <QString>

class ProfileCatalog final
{
public:
    explicit ProfileCatalog(QString storageFile = {});

    bool load(QString *errorMessage = nullptr);
    bool save(QString *errorMessage = nullptr) const;

    const QVector<PrinterProfile> &printers() const;
    const QVector<FilamentProfile> &filaments() const;
    const QVector<ProcessProfile> &processes() const;

    const PrinterProfile *selectedPrinter() const;
    const FilamentProfile *selectedFilament() const;
    const ProcessProfile *selectedProcess() const;

    bool selectPrinter(const QString &id);
    bool selectFilament(const QString &id);
    bool selectProcess(const QString &id);

    bool upsertPrinter(const PrinterProfile &profile);
    bool upsertFilament(const FilamentProfile &profile);
    bool upsertProcess(const ProcessProfile &profile);

    bool removePrinter(const QString &id);
    bool removeFilament(const QString &id);
    bool removeProcess(const QString &id);

    QString storageFilePath() const;

private:
    void installBuiltInProfiles();
    bool loadDocument(const QByteArray &document, QString *errorMessage);
    QByteArray serialize() const;

    QString storageFile_;
    QVector<PrinterProfile> printers_;
    QVector<FilamentProfile> filaments_;
    QVector<ProcessProfile> processes_;
    QString selectedPrinterId_;
    QString selectedFilamentId_;
    QString selectedProcessId_;
};
