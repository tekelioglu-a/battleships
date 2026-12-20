#include "mainwindow.h"
#include "coordinate.h"
#include "types.h"

#include <QAction>
#include <QCoreApplication>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QString>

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
    statusBar()->showMessage(tr("Ready — Stage 3 board and ship representation"));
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

/*
 * Preserve the original Help dialogue and obtain the board dimensions, ship
 * count and lengths from the new shared domain constants. The remainder of
 * the rules describes later gameplay; Stage 3 only implements deployment.
 */
void MainWindow::showRules()
{
    QMessageBox::information(
        this,
        tr("Game rules"),
        tr("Each player has a %1 × %2 board and a %3-ship fleet:\n"
           "Carrier (%4), battleship (%5), cruiser (%6), submarine (%7), "
           "and destroyer (%8).\n\n"
           "Ships are placed horizontally or vertically. They may touch, "
           "but must not overlap or extend beyond the board.\n\n"
           "The human player fires first. Players alternate after every "
           "valid shot, whether it hits or misses. Repeated shots are not allowed.\n\n"
           "The first player to sink all five opposing ships wins.\n\n"
           "Gameplay will be added in subsequent development stages.")
            // Keep the existing translatable rules help, but derive numerical
            // values from the core instead of maintaining a second rule table.
            .arg(battleships::kBoardRows)
            .arg(battleships::kBoardColumns)
            .arg(static_cast<int>(battleships::kFleetShipCount))
            .arg(battleships::shipLength(battleships::ShipType::AircraftCarrier))
            .arg(battleships::shipLength(battleships::ShipType::Battleship))
            .arg(battleships::shipLength(battleships::ShipType::Cruiser))
            .arg(battleships::shipLength(battleships::ShipType::Submarine))
            .arg(battleships::shipLength(battleships::ShipType::Destroyer)));
}

void MainWindow::showAbout()
{
    QMessageBox::about(
        this,
        tr("About Naval Battle"),
        tr("Naval Battle %1\n"
           "Stage 3 — Board and ship representation\n\n"
           "A desktop naval strategy game developed in C++17 with Qt 6 Widgets.")
            .arg(QCoreApplication::applicationVersion()));
}
