#pragma once

#include <QDialog>

class QLabel;
class QProgressBar;
class QPushButton;
class QStackedWidget;

namespace gymtrack {

/* Tutorial de bienvenida de cinco pasos, en español sencillo. */
class WelcomeTutorialDialog : public QDialog
{
    Q_OBJECT

public:
    explicit WelcomeTutorialDialog(QWidget *parent = nullptr);

private slots:
    void goNext();
    void goPrevious();
    void skip();
    void finish();
    void updateControls();

private:
    QWidget *buildContent();
    QWidget *buildPage1();
    QWidget *buildPage2();
    QWidget *buildPage3();
    QWidget *buildPage4();
    QWidget *buildPage5();

    QStackedWidget *m_pages = nullptr;
    QLabel *m_stepLabel = nullptr;
    QProgressBar *m_progress = nullptr;
    QPushButton *m_previousButton = nullptr;
    QPushButton *m_nextButton = nullptr;
    QPushButton *m_skipButton = nullptr;
    QPushButton *m_finishButton = nullptr;
};

} // namespace gymtrack
