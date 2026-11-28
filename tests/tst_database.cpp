#include <QtTest>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include "persistence/Database.h"
#include "persistence/Sql.h"

using namespace gymtrack::persistence;

class DatabaseTest : public QObject
{
    Q_OBJECT
private slots:
    void schemaAndReopen()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const QString path = directory.filePath(QStringLiteral("nested/test.sqlite"));
        {
            Database database(path);
            auto db = database.connection();
            auto version = sql(db, QStringLiteral("PRAGMA user_version"));
            QVERIFY(version.next());
            QCOMPARE(version.value(0).toInt(), 1);
            auto foreignKeys = sql(db, QStringLiteral("PRAGMA foreign_keys"));
            QVERIFY(foreignKeys.next());
            QCOMPARE(foreignKeys.value(0).toInt(), 1);
            auto users = sql(db, QStringLiteral("SELECT count(*) FROM users"));
            QVERIFY(users.next());
            QCOMPARE(users.value(0).toInt(), 1);
        }
        Database reopened(path);
        auto users = sql(reopened.connection(), QStringLiteral("SELECT count(*) FROM users"));
        QVERIFY(users.next());
        QCOMPARE(users.value(0).toInt(), 1);
        QVERIFY_EXCEPTION_THROWN(sql(reopened.connection(),
            QStringLiteral("INSERT INTO routines VALUES('bad',99,'Bad','','push',0)")), std::runtime_error);
    }
    void rejectsFutureSchema()
    {
        QTemporaryDir directory;
        const auto path = directory.filePath(QStringLiteral("future.sqlite"));
        {
            Database database(path);
            sql(database.connection(), QStringLiteral("PRAGMA user_version=99"));
        }
        QVERIFY_EXCEPTION_THROWN(Database database(path), std::runtime_error);
    }
    void sqliteDriverAvailable()
    {
        QVERIFY(QSqlDatabase::isDriverAvailable(QStringLiteral("QSQLITE")));
        {
            auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("probe"));
            db.setDatabaseName(QStringLiteral(":memory:"));
            QVERIFY(db.open());
            QSqlQuery query(db);
            QVERIFY(query.exec(QStringLiteral("SELECT sqlite_version()")));
            QVERIFY(query.next());
            QVERIFY(!query.value(0).toString().isEmpty());
        }
        QSqlDatabase::removeDatabase(QStringLiteral("probe"));
    }
};

QTEST_GUILESS_MAIN(DatabaseTest)
#include "tst_database.moc"
