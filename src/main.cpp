#include "disks_controller.h"
#include "backend/storage_backend.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QStandardPaths>
#include <QTranslator>

#include <freesbee/application.h>

namespace {

void installTranslations(QCoreApplication &app)
{
    auto *translator = new QTranslator(&app);
    const QLocale locale = QLocale::system();

    QStringList dirs;
#ifdef DISKS_BUILD_TRANSLATIONS
    dirs.append(QStringLiteral(DISKS_BUILD_TRANSLATIONS));
#endif
#ifdef DISKS_INSTALL_TRANSLATIONS
    dirs.append(QStringLiteral(DISKS_INSTALL_TRANSLATIONS));
#endif
    dirs.append(QStandardPaths::locateAll(
        QStandardPaths::GenericDataLocation,
        QStringLiteral("freesbee-disks/translations"),
        QStandardPaths::LocateDirectory));

    for (const QString &dir : dirs) {
        if (translator->load(locale, QStringLiteral("freesbee-disks"), QStringLiteral("_"), dir)) {
            app.installTranslator(translator);
            return;
        }
    }
    delete translator;
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("freesbee-disks"));
    app.setApplicationDisplayName(QCoreApplication::translate("main", "Disks"));
    app.setApplicationVersion(QStringLiteral(DISKS_VERSION));
    app.setOrganizationName(QStringLiteral("Freesbee"));
    app.setOrganizationDomain(QStringLiteral("freesbee.dev"));
    app.setDesktopFileName(QStringLiteral("freesbee-disks"));
    app.setWindowIcon(QIcon(QStringLiteral(":/qt/qml/Freesbee/Disks/assets/icons/freesbee-disks.svg")));

    installTranslations(app);

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate(
        "main", "Disk, ZFS pool, dataset, snapshot, and boot environment viewer for Freesbee."));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption demoOpt(
        QStringLiteral("demo"),
        QCoreApplication::translate("main", "Run with deterministic sample FreeBSD + ZFS storage data."));
    const QCommandLineOption demoNoZfsOpt(
        QStringLiteral("demo-no-zfs"),
        QCoreApplication::translate("main", "Run with sample UFS-only (non-ZFS) storage data."));
    const QCommandLineOption darkOpt(
        QStringLiteral("dark"),
        QCoreApplication::translate("main", "Start in dark mode."));
    const QCommandLineOption pageOpt(
        QStringLiteral("page"),
        QCoreApplication::translate("main", "Initial view: disks, pools, datasets, or be."),
        QStringLiteral("name"),
        QStringLiteral("disks"));

    parser.addOption(demoOpt);
    parser.addOption(demoNoZfsOpt);
    parser.addOption(darkOpt);
    parser.addOption(pageOpt);
    parser.process(app);

    const bool demoMode = parser.isSet(demoOpt);
    const bool demoNoZfs = parser.isSet(demoNoZfsOpt);
    const bool startDark = parser.isSet(darkOpt);

    QString initialPage = parser.value(pageOpt).toLower();
    if (initialPage != QStringLiteral("disks") &&
        initialPage != QStringLiteral("pools") &&
        initialPage != QStringLiteral("datasets") &&
        initialPage != QStringLiteral("be")) {
        initialPage = QStringLiteral("disks");
    }

    auto backend = freesbee::disks::createStorageBackend(demoMode, demoNoZfs);
    DisksController controller(std::move(backend), startDark, initialPage);

    QQmlApplicationEngine engine;
    Freesbee::prepareEngine(engine);
    engine.setInitialProperties({{QStringLiteral("controller"), QVariant::fromValue(&controller)}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     []() { QCoreApplication::exit(1); }, Qt::QueuedConnection);

    engine.loadFromModule(QStringLiteral("Freesbee.Disks"), QStringLiteral("Main"));
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
