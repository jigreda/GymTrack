#pragma once

#include <QList>
#include <QStringList>
#include <QVector>
#include <QWidget>

#include "core/RoutineModels.h"

class QBoxLayout;
class QButtonGroup;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

namespace gymtrack {
class RoutineCard;
namespace core {
class GymSession;
}

/* Pantalla 3: gestión de rutinas con selección por id y guardado automático. */
class RutinasWidget : public QWidget
{
    Q_OBJECT

public:
    explicit RutinasWidget(core::GymSession *session, QWidget *parent = nullptr);
    void applyExternalSearch(const QString &query);

private slots:
    void selectRoutine(int index);
    void reloadRoutines();
    void openNewRoutineDialog();
    void openEditRoutineDialog();
    void openExerciseConfigDialog();
    void removeSelectedExercise();
    void deleteCurrentRoutine();
    void duplicateCurrentRoutine();
    void moveSelectedExerciseUp();
    void moveSelectedExerciseDown();

private:
    QWidget *buildContent();
    void rebuildRoutineCards();
    bool routineMatchesFilter(const core::Routine &routine,
                              const core::RoutineSummary &summary,
                              int filterId) const;
    void refreshDetail();
    const core::Routine *currentRoutine() const;
    bool persistRoutine(const core::Routine &routine);
    QString currentRoutineId() const;
    void addExerciseFromConfig(const core::RoutineExercise &config);
    void editExerciseInRoutine(const QString &exerciseId);
    void moveSelectedExercise(int delta);
    void removeExerciseFromRoutine(const QString &exerciseId);
    void selectExerciseInTable(const QString &exerciseId);
    void rememberSelectedExercise(int row);
    void updateSelectedIndicator();

    core::GymSession *m_session = nullptr;
    QList<RoutineCard *> m_routineCards;
    QVector<core::RoutinePresentation> m_presentations;
    QStringList m_routineIds;
    QBoxLayout *m_cardsLayout = nullptr;
    QLabel *m_detailTitle = nullptr;
    QLabel *m_detailDescription = nullptr;
    QLabel *m_selectedIndicator = nullptr;
    QLabel *m_autoSaveIndicator = nullptr;
    QTableWidget *m_detailTable = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QButtonGroup *m_filterGroup = nullptr;
    QString m_selectedRoutineId;
    QString m_selectedExerciseId;
    int m_currentIndex = 0; // Solo compatibilidad interna; la selección real es por id.
};

} // namespace gymtrack
