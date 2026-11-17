#pragma once

#include <QList>
#include <QWidget>

class QLabel;
class QTableWidget;

namespace gymtrack {
class RoutineCard;
}

namespace gymtrack {

/* Pantalla 3: gestión visual de rutinas (módulo de Diego). */
class RutinasWidget : public QWidget
{
    Q_OBJECT

public:
    explicit RutinasWidget(QWidget *parent = nullptr);

private slots:
    void selectRoutine(int index);
    void openNewRoutineDialog();
    void openEditRoutineDialog();
    void openExerciseConfigDialog();

private:
    QWidget *buildContent();
    void refreshDetail(int index);

    QList<RoutineCard *> m_routineCards;
    QLabel *m_detailTitle = nullptr;
    QLabel *m_detailDescription = nullptr;
    QTableWidget *m_detailTable = nullptr;
    int m_currentIndex = 0;
};

} // namespace gymtrack
