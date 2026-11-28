#include "MainWindow.h"
#include "Theme.h"

#include <QApplication>
#include <QString>
#include <QMessageBox>
#include <exception>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName(QStringLiteral("GymTrack"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));
    app.setOrganizationName(QStringLiteral("GymTrack"));

    const QString styleSheet = gymtrack::theme::styleSheet();
    if (!styleSheet.isEmpty()) {
        app.setStyleSheet(styleSheet);
    }

    try {
        MainWindow window;
        window.show();
        return app.exec();
    } catch (const std::exception &error) {
        QMessageBox::critical(nullptr, QStringLiteral("No se pudo abrir GymTrack"),
            QStringLiteral("No se pudo abrir o migrar la base de datos. No se reemplazarán tus datos.\n\n%1")
                .arg(QString::fromUtf8(error.what())));
        return 1;
    }
}
