#include "mainwindow.h"

#include <QAction>
#include <QCoreApplication>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Naval Battle"));
    setMinimumSize(640, 400);
    resize(960, 600);

    // Replace this placeholder with the two board widgets in Stage 6.
    auto *placeholder = new QLabel(tr("No active game"), this);
    placeholder->setObjectName(QStringLiteral("gamePlaceholder"));
    placeholder->setAlignment(Qt::AlignCenter);
    setCentralWidget(placeholder);

    createMenus();
    statusBar()->showMessage(tr("Ready — Stage 2 project skeleton"));
}

void MainWindow::createMenus()
{
    auto *gameMenu = menuBar()->addMenu(tr("&Game"));
    gameMenu->setObjectName(QStringLiteral("gameMenu"));

    auto *newGameAction = gameMenu->addAction(tr("&New Game"));
    newGameAction->setObjectName(QStringLiteral("newGameAction"));
    newGameAction->setShortcut(QKeySequence(QKeySequence::New));
    // Deliberately disabled until we have a playable game engine and setup UI.
    newGameAction->setEnabled(false);
    newGameAction->setStatusTip(tr("Available when game setup is implemented"));

    gameMenu->addSeparator();

    auto *exitAction = gameMenu->addAction(tr("E&xit"));
    exitAction->setObjectName(QStringLiteral("exitAction"));
    exitAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Q")));
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    auto *helpMenu = menuBar()->addMenu(tr("&Help"));
    helpMenu->setObjectName(QStringLiteral("helpMenu"));

    auto *rulesAction = helpMenu->addAction(tr("&Rules"));
    rulesAction->setObjectName(QStringLiteral("rulesAction"));
    connect(rulesAction, &QAction::triggered, this, &MainWindow::showRules);

    auto *aboutAction = helpMenu->addAction(tr("&About Naval Battle"));
    aboutAction->setObjectName(QStringLiteral("aboutAction"));
    connect(aboutAction, &QAction::triggered, this, &MainWindow::showAbout);
}

void MainWindow::showRules()
{
    QMessageBox::information(
        this,
        tr("Game rules"),
        tr("Each player has a 10 × 10 board and a five-ship fleet:\n"
           "Carrier (5), battleship (4), cruiser (3), submarine (3), "
           "and destroyer (2).\n\n"
           "Ships are placed horizontally or vertically. They may touch, "
           "but must not overlap or extend beyond the board.\n\n"
           "The human player fires first. Players alternate after every "
           "valid shot, whether it hits or misses. Repeated shots are not allowed.\n\n"
           "The first player to sink all five opposing ships wins.\n\n"
           "Gameplay will be added in subsequent development stages."));
}

void MainWindow::showAbout()
{
    QMessageBox::about(
        this,
        tr("About Naval Battle"),
        tr("Naval Battle %1\n"
           "Stage 2 — Qt 6 project skeleton\n\n"
           "A desktop naval strategy game developed in C++17 with Qt 6 Widgets.")
            .arg(QCoreApplication::applicationVersion()));
}
