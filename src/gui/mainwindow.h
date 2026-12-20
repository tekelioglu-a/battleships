#ifndef BATTLESHIPS_MAINWINDOW_H
#define BATTLESHIPS_MAINWINDOW_H

#include <QMainWindow>

// Responsible for application menus and the initial window.
// Future stages will add game presentation, not game rules, here.
class MainWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void createMenus();
    void showRules();
    void showAbout();
};

#endif // BATTLESHIPS_MAINWINDOW_H
