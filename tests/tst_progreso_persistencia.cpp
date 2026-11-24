#include <QtTest>
#include <QCoreApplication>
#include <QSqlDatabase>
#include <QTemporaryDir>
#include <QUuid>

#include "core/Entrenamiento.h"
#include "database/DatabaseManager.h"
#include "database/EntrenamientoRepository.h"

using namespace gymtrack;
using namespace gymtrack::core;
using namespace gymtrack::database;

namespace {

QString uniqueConnection()
{
    return QStringLiteral("tst_repo_") + QUuid::createUuid().toString(QUuid::WithoutBraces);
}

Entrenamiento ejemplo(const QDate &fecha = QDate(2026, 11, 5))
{
    Entrenamiento entrenamiento(0, QStringLiteral("routine-push"),
                                QStringLiteral("Push A"), fecha);
    entrenamiento.addSerie(SerieRealizada(0, QStringLiteral("1"),
                                          QStringLiteral("Press de banca"), 1, 10, 60.0));
    entrenamiento.addSerie(SerieRealizada(0, QStringLiteral("1"),
                                          QStringLiteral("Press de banca"), 2, 10, 65.0));
    return entrenamiento;
}

} // namespace

class ProgresoPersistenciaTest : public QObject
{
    Q_OBJECT

private slots:
    void crearYRecuperar();
    void variasSeriesConPesosDiferentes();
    void editarConservandoId();
    void eliminarSeriesAsociadas();
    void persistenciaTrasReiniciar();
};

void ProgresoPersistenciaTest::crearYRecuperar()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    DatabaseManager db(dir.filePath(QStringLiteral("progress.sqlite")), uniqueConnection());
    QString error;
    QVERIFY2(db.open(&error), qPrintable(error));
    EntrenamientoRepository repo(&db);

    int id = 0;
    QVERIFY(repo.crear(ejemplo(), &id, &error));
    QVERIFY(id > 0);
    const QVector<Entrenamiento> guardados = repo.listar();
    QCOMPARE(guardados.size(), 1);
    QCOMPARE(guardados.first().id(), id);
    QCOMPARE(guardados.first().rutinaNombre(), QStringLiteral("Push A"));
    QCOMPARE(guardados.first().series().size(), 2);
}

void ProgresoPersistenciaTest::variasSeriesConPesosDiferentes()
{
    QTemporaryDir dir;
    DatabaseManager db(dir.filePath(QStringLiteral("progress.sqlite")), uniqueConnection());
    QVERIFY(db.open());
    EntrenamientoRepository repo(&db);

    Entrenamiento entrenamiento = ejemplo();
    entrenamiento.addSerie(SerieRealizada(0, QStringLiteral("1"),
                                          QStringLiteral("Press de banca"), 3, 8, 70.0));
    QVERIFY(repo.crear(entrenamiento));

    const QVector<SerieRealizada> series = repo.seriesDe(1);
    QCOMPARE(series.size(), 3);
    QCOMPARE(series.at(0).pesoKg(), 60.0);
    QCOMPARE(series.at(1).pesoKg(), 65.0);
    QCOMPARE(series.at(2).pesoKg(), 70.0);
    QCOMPARE(series.at(2).repeticiones(), 8);
}

void ProgresoPersistenciaTest::editarConservandoId()
{
    QTemporaryDir dir;
    DatabaseManager db(dir.filePath(QStringLiteral("progress.sqlite")), uniqueConnection());
    QVERIFY(db.open());
    EntrenamientoRepository repo(&db);

    int id = 0;
    QVERIFY(repo.crear(ejemplo(), &id));
    Entrenamiento editado = repo.listar().first();
    editado.series()[1].setRepeticiones(12);
    editado.series()[1].setPesoKg(72.5);

    QString error;
    QVERIFY(repo.actualizar(editado, &error));
    const QVector<Entrenamiento> guardados = repo.listar();
    QCOMPARE(guardados.size(), 1);
    QCOMPARE(guardados.first().id(), id);
    QCOMPARE(guardados.first().series().size(), 2);
    QCOMPARE(guardados.first().series().at(1).repeticiones(), 12);
    QCOMPARE(guardados.first().series().at(1).pesoKg(), 72.5);
}

void ProgresoPersistenciaTest::eliminarSeriesAsociadas()
{
    QTemporaryDir dir;
    DatabaseManager db(dir.filePath(QStringLiteral("progress.sqlite")), uniqueConnection());
    QVERIFY(db.open());
    EntrenamientoRepository repo(&db);

    int id = 0;
    QVERIFY(repo.crear(ejemplo(), &id));
    QVERIFY(repo.eliminar(id));
    QVERIFY(repo.listar().isEmpty());
    QVERIFY(repo.seriesDe(id).isEmpty());
    QVERIFY(!repo.existe(id));
}

void ProgresoPersistenciaTest::persistenciaTrasReiniciar()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("progress.sqlite"));
    const int id = [&path]() {
        DatabaseManager db(path, uniqueConnection());
        if (!db.open()) {
            return -1;
        }
        EntrenamientoRepository repo(&db);
        int created = 0;
        repo.crear(ejemplo(), &created);
        return created;
    }();
    QVERIFY(id > 0);

    DatabaseManager reabierta(path, uniqueConnection());
    QVERIFY(reabierta.open());
    EntrenamientoRepository repo(&reabierta);
    const QVector<Entrenamiento> guardados = repo.listar();
    QCOMPARE(guardados.size(), 1);
    QCOMPARE(guardados.first().id(), id);
    QCOMPARE(guardados.first().series().size(), 2);
}

int main(int argc, char *argv[])
{
    QCoreApplication::setOrganizationName(QStringLiteral("GymTrackTests"));
    QCoreApplication::setApplicationName(QStringLiteral("GymTrackTests"));
    QCoreApplication app(argc, argv);
    ProgresoPersistenciaTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_progreso_persistencia.moc"
