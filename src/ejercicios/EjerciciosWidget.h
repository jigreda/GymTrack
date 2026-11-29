#pragma once

#include <QWidget>
#include <QString>
#include <QVector>

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;

namespace gymtrack {
namespace core {
struct Exercise;
class GymSession;
}

/* Pantalla 2: catálogo visual de ejercicios (módulo de Wilber). */
class EjerciciosWidget : public QWidget
{
    Q_OBJECT

public:
    explicit EjerciciosWidget(QWidget *parent = nullptr);
    EjerciciosWidget(core::GymSession *session, QWidget *parent);
    void applyExternalSearch(const QString &query);

private slots:
    void applyFilters();
    void openNewExerciseDialog();
    void clearFilters();

private:
    QWidget *buildContent();
    void fillTable(const QVector<core::Exercise> &exercises);
    core::GymSession *m_session = nullptr;

    QLineEdit *m_searchEdit = nullptr;
    QComboBox *m_groupCombo = nullptr;
    QButtonGroup *m_categoryGroup = nullptr;
    QCheckBox *m_showArchivedCheck = nullptr;
    QTableWidget *m_table = nullptr;
    QLabel *m_emptyState = nullptr;
    QLabel *m_tableTitle = nullptr;
    QLabel *m_filterHint = nullptr;
};

} // namespace gymtrack
