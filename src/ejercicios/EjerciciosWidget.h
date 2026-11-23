#pragma once

#include <QWidget>
#include <QString>
#include <QVector>

class QButtonGroup;
class QComboBox;
class QLabel;
class QLineEdit;
class QTableWidget;

namespace gymtrack {
namespace core {
struct Exercise;
}

/* Pantalla 2: catálogo visual de ejercicios (módulo de Wilber). */
class EjerciciosWidget : public QWidget
{
    Q_OBJECT

public:
    explicit EjerciciosWidget(QWidget *parent = nullptr);

private slots:
    void applyFilters();
    void openNewExerciseDialog();
    void clearFilters();

private:
    QWidget *buildContent();
    void fillTable(const QVector<core::Exercise> &exercises);

    QLineEdit *m_searchEdit = nullptr;
    QComboBox *m_groupCombo = nullptr;
    QButtonGroup *m_categoryGroup = nullptr;
    QTableWidget *m_table = nullptr;
    QLabel *m_tableTitle = nullptr;
    QLabel *m_filterHint = nullptr;
};

} // namespace gymtrack
