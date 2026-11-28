#pragma once

#include <QList>
#include <QStringList>
#include <QVector>
#include <QWidget>

#include "core/RoutineModels.h"

class QBoxLayout;
class QLabel;
class QPushButton;
class QTableWidget;

namespace gymtrack {
class RoutineCard;
namespace core {
class GymSession;
}

/* Pantalla 3: gestión de rutinas con selección manual (módulo de Diego). */
class RutinasWidget : public QWidget
{
    Q_OBJECT

public:
    explicit RutinasWidget(core::GymSession *session, QWidget *parent = nullptr);

private slots:
    void selectRoutine(int index);
    void reloadRoutines();
    void openNewRoutineDialog();
    void openEditRoutineDialog();
    void openExerciseConfigDialog();
    void removeSelectedExercise();
    void deleteCurrentRoutine();
    void saveChanges();

private:
    QWidget *buildContent();
    void rebuildRoutineCards();
    void refreshDetail(int index);
    const core::Routine *currentRoutine() const;
    bool persistRoutine(const core::Routine &routine);
    QString currentRoutineId() const;
    void addExerciseFromConfig(const core::RoutineExercise &config);
    void editExerciseInRoutine(const QString &exerciseId);

    core::GymSession *m_session = nullptr;
    QList<RoutineCard *> m_routineCards;
    QVector<core::RoutinePresentation> m_presentations;
    QStringList m_routineIds;
    QBoxLayout *m_cardsLayout = nullptr;
    QLabel *m_detailTitle = nullptr;
    QLabel *m_detailDescription = nullptr;
    QTableWidget *m_detailTable = nullptr;
    int m_currentIndex = 0;
};

} // namespace gymtrack
