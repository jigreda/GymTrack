#include <QtTest>
#include <QCoreApplication>
#include <QDialog>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QTimer>

#include "MainWindow.h"
#include "Theme.h"
#include "core/TutorialPreferences.h"
#include "tutorial/WelcomeTutorialDialog.h"

using namespace gymtrack;

namespace {

QPushButton *findButton(QWidget *parent, const QString &text)
{
    for (QPushButton *button : parent->findChildren<QPushButton *>()) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

} // namespace

class TutorialTest : public QObject
{
    Q_OBJECT

private slots:
    void preferencesPersistInIniFile();
    void dialogNavigation();
    void skipClosesDialog();
    void firstRunAndManualReopen();
};

void TutorialTest::preferencesPersistInIniFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath(QStringLiteral("settings.ini"));

    QSettings first(path, QSettings::IniFormat);
    QVERIFY2(!tutorial::isCompleted(first), "La preferencia no debe existir al inicio");

    tutorial::markCompleted(first, true);
    QSettings second(path, QSettings::IniFormat);
    QVERIFY(tutorial::isCompleted(second));
}

void TutorialTest::dialogNavigation()
{
    WelcomeTutorialDialog dialog;
    QStackedWidget *pages = dialog.findChild<QStackedWidget *>();
    QVERIFY(pages);
    QCOMPARE(pages->count(), 5);
    QCOMPARE(pages->currentIndex(), 0);

    QPushButton *previous = findButton(&dialog, QStringLiteral("Anterior"));
    QPushButton *next = findButton(&dialog, QStringLiteral("Siguiente"));
    QPushButton *finish = findButton(&dialog, QStringLiteral("Comenzar"));
    QPushButton *skip = findButton(&dialog, QStringLiteral("Omitir"));
    QVERIFY(previous);
    QVERIFY(next);
    QVERIFY(finish);
    QVERIFY(skip);
    QVERIFY(!previous->isEnabled());
    QVERIFY(!next->isHidden());
    QVERIFY(finish->isHidden());

    for (int i = 0; i < 4; ++i) {
        next->click();
    }
    QCOMPARE(pages->currentIndex(), 4);
    QVERIFY(next->isHidden());
    QVERIFY(!finish->isHidden());
    QVERIFY(previous->isEnabled());

    previous->click();
    QCOMPARE(pages->currentIndex(), 3);

    next->click();
    QCOMPARE(pages->currentIndex(), 4);

    QSignalSpy spy(&dialog, &QDialog::finished);
    finish->click();
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toInt(), static_cast<int>(QDialog::Accepted));
}

void TutorialTest::skipClosesDialog()
{
    WelcomeTutorialDialog dialog;
    QPushButton *skip = findButton(&dialog, QStringLiteral("Omitir"));
    QVERIFY(skip);

    QSignalSpy spy(&dialog, &QDialog::finished);
    skip->click();
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toInt(), static_cast<int>(QDialog::Rejected));
}

void TutorialTest::firstRunAndManualReopen()
{
    QSettings settings;
    settings.remove(QString::fromLatin1(tutorial::CompletedKey));
    settings.sync();
    QVERIFY(!tutorial::isCompleted(settings));

    MainWindow window;

    QTimer::singleShot(100, [&window]() {
        if (auto *dialog = window.findChild<WelcomeTutorialDialog *>()) {
            if (auto *skip = findButton(dialog, QStringLiteral("Omitir"))) {
                skip->click();
            }
        }
    });
    QTest::qWait(300);

    QSettings afterFirstRun;
    QVERIFY(tutorial::isCompleted(afterFirstRun));

    QVERIFY(QMetaObject::invokeMethod(&window, "openTutorial", Qt::QueuedConnection));
    QTimer::singleShot(100, [&window]() {
        if (auto *dialog = window.findChild<WelcomeTutorialDialog *>()) {
            if (auto *skip = findButton(dialog, QStringLiteral("Omitir"))) {
                skip->click();
            }
        }
    });
    QTest::qWait(300);

    QSettings afterReopen;
    QVERIFY(tutorial::isCompleted(afterReopen));
}

int main(int argc, char *argv[])
{
    QTemporaryDir isolatedEnv;
    if (isolatedEnv.isValid()) {
        const QByteArray dirBytes = isolatedEnv.path().toUtf8();
        qputenv("XDG_DATA_HOME", dirBytes);
        qputenv("XDG_CONFIG_HOME", dirBytes);
        qputenv("LOCALAPPDATA", dirBytes);
        qputenv("APPDATA", dirBytes);
    }

    QCoreApplication::setOrganizationName(QStringLiteral("GymTrackTests"));
    QCoreApplication::setApplicationName(QStringLiteral("GymTrackTests"));

    QApplication app(argc, argv);
    const QString styleSheet = theme::styleSheet();
    if (!styleSheet.isEmpty()) {
        app.setStyleSheet(styleSheet);
    }

    TutorialTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_tutorial.moc"
