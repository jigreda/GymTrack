#include <QtTest>
#include <QSqlDatabase>
#include <QSqlQuery>

class DatabaseTest : public QObject
{
    Q_OBJECT
private slots:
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
