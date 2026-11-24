#include "HistorialCsvExporter.h"

#include "ProgresoCalculos.h"

#include <QFile>
#include <QStringConverter>
#include <QTextStream>

namespace gymtrack {
namespace core {

namespace {

QString escapar(const QString &valor)
{
    const bool necesitaComillas = valor.contains(QLatin1Char(','))
            || valor.contains(QLatin1Char('"'))
            || valor.contains(QLatin1Char('\n'))
            || valor.contains(QLatin1Char('\r'));
    if (!necesitaComillas) {
        return valor;
    }
    QString copia = valor;
    copia.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QStringLiteral("\"%1\"").arg(copia);
}

QString numero(double valor)
{
    return QString::number(valor, 'f', 2);
}

} // namespace

bool HistorialCsvExporter::exportar(const QString &ruta,
                                    const QVector<Entrenamiento> &sesiones,
                                    QString *error) const
{
    if (ruta.trimmed().isEmpty()) {
        if (error) {
            *error = QStringLiteral("La ruta del archivo CSV está vacía.");
        }
        return false;
    }

    QFile archivo(ruta);
    if (!archivo.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        if (error) {
            *error = QStringLiteral("No se pudo crear el archivo CSV: %1")
                         .arg(archivo.errorString());
        }
        return false;
    }

    QTextStream stream(&archivo);
    stream.setEncoding(QStringConverter::Utf8);
    stream << QStringLiteral("Fecha,Rutina,Ejercicio,Numero de serie,Repeticiones,Peso (kg),Volumen (kg)\n");

    for (const Entrenamiento &entrenamiento : sesiones) {
        const QString fecha = entrenamiento.fecha().toString(Qt::ISODate);
        const QString rutina = entrenamiento.rutinaNombre();
        for (const SerieRealizada &serie : entrenamiento.series()) {
            stream << escapar(fecha) << QLatin1Char(',')
                   << escapar(rutina) << QLatin1Char(',')
                   << escapar(serie.ejercicioNombre()) << QLatin1Char(',')
                   << serie.numeroSerie() << QLatin1Char(',')
                   << serie.repeticiones() << QLatin1Char(',')
                   << numero(serie.pesoKg()) << QLatin1Char(',')
                   << numero(calculos::volumenSerie(serie)) << QLatin1Char('\n');
        }
    }

    stream.flush();
    if (stream.status() != QTextStream::Ok || archivo.error() != QFile::NoError) {
        if (error) {
            *error = QStringLiteral("No se pudo escribir el archivo CSV: %1")
                         .arg(archivo.errorString());
        }
        return false;
    }
    return true;
}

} // namespace core
} // namespace gymtrack
