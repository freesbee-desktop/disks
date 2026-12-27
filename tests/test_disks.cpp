#include "backend/demo_backend.h"
#include "storage_parsers.h"

#include <QDateTime>
#include <QLocale>
#include <cstdio>
#include <cstdlib>

using namespace freesbee::disks;

namespace {

int g_failures = 0;

void expect(bool cond, const char *msg)
{
    if (!cond) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_failures;
    }
}

void testFreeBsdParsers()
{
    const QString geomOut = QStringLiteral(
        "Geom name: nvd0\n"
        "Providers:\n"
        "1. Name: nvd0\n"
        "   Mediasize: 1000204886016 (932G)\n"
        "   Sectorsize: 512\n"
        "   descr: Samsung SSD 990 PRO 1TB\n"
        "   ident: S73VNJ0W812401\n\n"
        "Geom name: da0\n"
        "Providers:\n"
        "1. Name: da0\n"
        "   Mediasize: 128000000000 (119G)\n"
        "   Sectorsize: 512\n"
        "   descr: SanDisk Extreme Pro USB\n"
        "   ident: 4C530001\n");

    const auto disks = parseGeomDiskList(geomOut);
    expect(disks.size() == 2, "parseGeomDiskList parses 2 disks");
    expect(disks[0].name == QStringLiteral("nvd0") && disks[0].bus == QStringLiteral("NVMe"), "nvd0 classified NVMe");
    expect(disks[1].name == QStringLiteral("da0") && disks[1].removable, "da0 classified removable USB");

    const QString gpartOut = QStringLiteral(
        "=>        40  1953525088  nvd0  GPT  (932G)\n"
        "          40      532480     1  efi  (260M)\n"
        "      532520     8388608     2  freebsd-swap  (4.0G)\n"
        "     8921128  1944604000     3  freebsd-zfs  (927G)\n");

    const auto partMap = parseGpartShow(gpartOut);
    expect(partMap.contains(QStringLiteral("nvd0")), "parseGpartShow finds nvd0");
    expect(partMap.value(QStringLiteral("nvd0")).first == QStringLiteral("GPT"), "GPT scheme parsed");
    expect(partMap.value(QStringLiteral("nvd0")).second.size() == 3, "3 partitions parsed");
    expect(partMap.value(QStringLiteral("nvd0")).second[2].device == QStringLiteral("nvd0p3"), "partition device name");

    const QString zpoolOut = QStringLiteral("zroot\t987842478080\t266717485465\t721124992615\tONLINE\n");
    auto pools = parseZpoolList(zpoolOut);
    expect(pools.size() == 1 && pools[0].name == QStringLiteral("zroot") && pools[0].health == QStringLiteral("ONLINE"),
           "parseZpoolList parses zroot");

    const QString statusOut = QStringLiteral(
        "  pool: zroot\n"
        " state: ONLINE\n"
        "  scan: scrub repaired 0B in 00:14:22 with 0 errors on Sun Dec 22\n"
        "config:\n"
        "\tNAME        STATE     READ WRITE CKSUM\n"
        "\tzroot       ONLINE       0     0     0\n"
        "\t  nvd0p3    ONLINE       0     0     0\n"
        "errors: No known data errors\n");
    applyZpoolStatus(statusOut, pools);
    expect(pools[0].vdevs.size() == 1 && pools[0].vdevs[0].name == QStringLiteral("nvd0p3"),
           "applyZpoolStatus extracts vdevs");
    expect(pools[0].scrubSummary.contains(QStringLiteral("00:14:22")), "applyZpoolStatus extracts scrub summary");

    const QString zfsOut = QStringLiteral("zroot/usr/home\t153115590656\t720480763904\t148605861888\t4509715660\t/usr/home\n");
    const auto datasets = parseZfsDatasets(zfsOut);
    expect(datasets.size() == 1 && datasets[0].mountPoint == QStringLiteral("/usr/home"), "parseZfsDatasets");

    const QString snapOut = QStringLiteral("zroot/usr/home@weekly-2026-12-26\t1503238553\t148605861888\t1766718000\n");
    const auto snaps = parseZfsSnapshots(snapOut);
    expect(snaps.size() == 1 && snaps[0].shortName == QStringLiteral("weekly-2026-12-26"), "parseZfsSnapshots");

    const QString beOut = QStringLiteral(
        "default\tNR\t/\t14.8G\t2026-11-02 09:15\n"
        "freesbee-2026-12-25-1840\t-\t-\t2.1G\t2026-12-25 18:40\n");
    const auto bes = parseBectlList(beOut);
    expect(bes.size() == 2 && bes[0].activeNow && bes[0].activeNext && !bes[0].automatic, "parseBectlList default");
    expect(bes[1].automatic && !bes[1].activeNow, "parseBectlList detects automatic Updates BE");

    const QString smartOut = QStringLiteral(
        "SMART overall-health self-assessment test result: PASSED\n"
        "Temperature:                        36 Celsius\n"
        "Percentage Used:                    2%\n"
        "Power On Hours:                     1,420\n");
    const SmartSummary sm = parseSmartctlOutput(smartOut, true);
    expect(sm.available && sm.healthy && sm.temperatureC == 36 && sm.wearPercent == 2 && sm.powerOnHours == 1420,
           "parseSmartctlOutput extracts health/temp/wear/hours");
}

void testDemoBackends()
{
    DemoBackend zfsDemo(false);
    const StorageSnapshot s1 = zfsDemo.query();
    expect(s1.hasZfs && s1.hasBootEnvironments && s1.disks.size() == 2 && s1.pools.size() == 2 && s1.bootEnvironments.size() == 4,
           "DemoBackend with ZFS populated");

    DemoBackend noZfsDemo(true);
    const StorageSnapshot s2 = noZfsDemo.query();
    expect(!s2.hasZfs && !s2.hasBootEnvironments && !s2.beUnavailableReason.isEmpty(),
           "DemoBackend without ZFS explains gracefully");
}

void testSecurityBoundaries()
{
    // 1. Snapshot browse path validation (blocks traversal, control chars, symlinks/special mounts)
    QString resolved;
    expect(isSafeSnapshotBrowsePath(QStringLiteral("/usr/home"), QStringLiteral("weekly-2026-12-26"), &resolved)
           && resolved == QStringLiteral("/usr/home/.zfs/snapshot/weekly-2026-12-26"),
           "valid snapshot path accepted");
    expect(isSafeSnapshotBrowsePath(QStringLiteral("/"), QStringLiteral("root-snap"), &resolved)
           && resolved == QStringLiteral("/.zfs/snapshot/root-snap"),
           "root mount snapshot path accepted");
    expect(!isSafeSnapshotBrowsePath(QStringLiteral("/usr/home"), QStringLiteral("../etc")), "traversal snapshot rejected");
    expect(!isSafeSnapshotBrowsePath(QStringLiteral("/usr/home"), QStringLiteral("a/b")), "slash in snapshot rejected");
    expect(!isSafeSnapshotBrowsePath(QStringLiteral("/usr/home"), QStringLiteral("a\\b")), "backslash in snapshot rejected");
    expect(!isSafeSnapshotBrowsePath(QStringLiteral("/usr/home"), QStringLiteral(".")), "dot snapshot rejected");
    expect(!isSafeSnapshotBrowsePath(QStringLiteral("/usr/home"), QStringLiteral("snap\nrm")), "newline in snapshot rejected");
    expect(!isSafeSnapshotBrowsePath(QStringLiteral("/usr/home"), QString(200, QLatin1Char('a'))), "oversized snapshot rejected");
    expect(!isSafeSnapshotBrowsePath(QStringLiteral("/usr/../etc"), QStringLiteral("snap1")), "traversal mountpoint rejected");
    expect(!isSafeSnapshotBrowsePath(QStringLiteral("/usr/home\x1B"), QStringLiteral("snap1")), "control char mountpoint rejected");
    expect(!isSafeSnapshotBrowsePath(QStringLiteral("none"), QStringLiteral("snap1")), "unmounted dataset rejected");
    expect(!isSafeSnapshotBrowsePath(QStringLiteral("legacy"), QStringLiteral("snap1")), "legacy mount rejected");

    // 2. External URL validation
    expect(isSafeExternalUrl(QStringLiteral("https://docs.freebsd.org/en/books/handbook/zfs/")), "valid https URL allowed");
    expect(!isSafeExternalUrl(QStringLiteral("http://docs.freebsd.org/")), "http URL rejected");
    expect(!isSafeExternalUrl(QStringLiteral("file:///etc/passwd")), "file:// URL rejected");
    expect(!isSafeExternalUrl(QStringLiteral("javascript:alert(1)")), "javascript: rejected");
    expect(!isSafeExternalUrl(QStringLiteral("data:text/html,<script>alert(1)</script>")), "data: rejected");
    expect(!isSafeExternalUrl(QStringLiteral("https://user:pass@docs.freebsd.org/")), "userinfo rejected");
    expect(!isSafeExternalUrl(QStringLiteral("https:///no-host")), "empty host rejected");
    expect(!isSafeExternalUrl(QStringLiteral("https://docs.freebsd.org/\n")), "newline URL rejected");

    // 3. Text sanitization (BiDi overrides/isolates, control chars, maxLength cap)
    const QString dirty = QStringLiteral("disk\u202Eevil\u2066iso\u2069\x1B[31m\nfoo");
    const QString clean = sanitizeText(dirty, 32);
    expect(!clean.contains(QChar(0x202E)), "BiDi RLO stripped");
    expect(!clean.contains(QChar(0x2066)) && !clean.contains(QChar(0x2069)), "BiDi isolates stripped");
    expect(!clean.contains(QLatin1Char('\x1B')), "ANSI escape stripped");
    expect(sanitizeText(QString(500, QLatin1Char('x')), 40).size() == 40, "sanitizeText enforces maxLength");

    // 4. Hostile/malformed parser input resilience
    const auto badDisks = parseGeomDiskList(QStringLiteral(
        "Geom name: nvd0\u202E\n"
        "   Mediasize: notanumber\n"
        "   Sectorsize: 0\n"
        "   descr: <script>alert(1)</script>\x1B[31m\n"));
    expect(badDisks.size() == 1 && !badDisks[0].name.contains(QChar(0x202E)) && badDisks[0].sectorSize >= 512,
           "parseGeomDiskList sanitizes hostile input and clamps sector size");

    expect(parseZpoolList(QStringLiteral("broken\tline\n")).isEmpty(), "malformed zpool line ignored");
    expect(parseZfsSnapshots(QStringLiteral("nosnapshotsep\t10\t10\t1000\n")).isEmpty(), "malformed snapshot ignored");
    expect(parseBectlList(QStringLiteral("badrow\n")).isEmpty(), "malformed bectl line ignored");
}

// A failing drive must never read "OK", even when it reports a temperature
// (nearly all do).
void testSmartReporting()
{
    const SmartSummary failing = parseSmartctlOutput(QStringLiteral(
        "SMART overall-health self-assessment test result: FAILED!\n"
        "Temperature:                        51 Celsius\n"), true);
    expect(failing.available && !failing.healthy, "FAILED is parsed as unhealthy");
    expect(smartBadgeText(failing).contains(QStringLiteral("Warning")) && !smartBadgeText(failing).contains(QStringLiteral("OK")),
           "a failing drive with a temperature shows a warning, not OK");

    const SmartSummary denied = parseSmartctlOutput(QStringLiteral(
        "smartctl 7.4 2023-08-01 r5530 [FreeBSD 15.1-RELEASE amd64] (local build)\n"
        "Smartctl open device: /dev/ada0 failed: Permission denied\n"), true);
    expect(denied.needsRoot && !denied.available, "Permission denied is recognized");
    expect(smartDetailText(denied).contains(QStringLiteral("administrator")), "the detail says rights are needed");
}

void testBootEnvironmentDetails()
{
    const auto bes = parseBectlList(QStringLiteral(
        "freesbee-test\t-\t-\t1G\t2026-12-01 10:00\n"
        "freesbee-2026-12-25-1840\t-\t-\t2.1G\t2026-12-25 18:40\n"));
    expect(bes.size() == 2 && !bes[0].automatic && bes[1].automatic,
           "only Updates' own names count as automatic");

    StorageSnapshot snap;
    snap.bootEnvironments = bes;
    DatasetInfo root;
    root.name = QStringLiteral("zroot/ROOT/freesbee-2026-12-25-1840");
    root.mountPoint = QStringLiteral("-");
    root.usedBytes = 2254857830ULL; // 2.1 GiB
    root.createdSecs = QDateTime(QDate(2026, 12, 25), QTime(18, 40)).toSecsSinceEpoch();
    snap.datasets = {root};
    QLocale::setDefault(QLocale(QLocale::Portuguese, QLocale::Brazil));
    enrichStorageSnapshot(snap);
    expect(snap.bootEnvironments[1].spaceText == QStringLiteral("2,1 GiB"), "boot environment space from its dataset, in the locale");
    expect(snap.bootEnvironments[1].createdText.startsWith(QStringLiteral("25/12/2026")), "boot environment date in the locale");
    expect(snap.bootEnvironments[0].spaceText == QStringLiteral("1G"), "without a dataset, bectl's text stays");
    QLocale::setDefault(QLocale::c());

    expect(!hasBootEnvironmentLayout(snap), "no ROOT dataset mounted at /");
    snap.datasets[0].mountPoint = QStringLiteral("/");
    expect(hasBootEnvironmentLayout(snap), "a ROOT dataset at / means boot environments exist");
}

} // namespace

int main()
{
    QLocale::setDefault(QLocale::c());

    testSmartReporting();
    testBootEnvironmentDetails();
    testFreeBsdParsers();
    testDemoBackends();
    testSecurityBoundaries();

    if (g_failures > 0) {
        std::fprintf(stderr, "%d test(s) failed.\n", g_failures);
        return EXIT_FAILURE;
    }
    std::printf("All disks_core tests passed.\n");
    return EXIT_SUCCESS;
}
