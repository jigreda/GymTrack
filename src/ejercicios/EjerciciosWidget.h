#pragma once

#include <QWidget>
#include <QString>

class QComboBox;
class QLineEdit;
class QTableWidget;

namespace gymtrack {

/* Pantalla 2: catálogo visual de ejercicios (módulo de Wilber). */
class EjerciciosWidget : public QWidget
{
    Q_OBJECT

public:
    explicit EjerciciosWidget(QWidget *parent = nullptr);

private slots:
    void openNewExerciseDialog();
    void clearFilters();

private:
    QWidget *buildContent();
    void fillTable(QTableWidget *table);

    QLineEdit *m_searchEdit = nullptr;
    QComboBox *m_groupCombo = nullptr;
};

} // namespace gymtrack
