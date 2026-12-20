#include "mainwindow.h"
#include "gui_test_support.h"
#include "test_support.h"
#include "sessionstore.h"
#include "jsonfile.h"
#include "history.h"
#include "preferences.h"
#include "heatmapdialog.h"

#include <QAction>
#include <QComboBox>
#include <QApplication>
#include <QDialog>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QJsonArray>
#include <QLockFile>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QDir>

#include <cstdlib>
#include <iostream>
#include <vector>

namespace {
using namespace battleships;
using namespace battleships::tests;
using namespace battleships::persistence;
QString root;
QString snapshotPath;

/** @brief Create an independent deterministic session with legal fleets. */
Session fixture(bool battle)
{
    Session session;
    session.id = newSessionId();
    session.difficulty = Difficulty::Hard;
    session.placementRng.seed(332);
    session.targetingRng.seed(444);
    if (!session.game.autoDeployFleet(PlayerSide::Human, session.placementRng))
        std::abort();
    if (battle && (!session.game.autoDeployFleet(PlayerSide::Computer, session.placementRng)
        || session.game.startBattle() != StartResult::Started)) std::abort();
    return session;
}

/** @brief Compare all canonical placements, observed damage and public history. */
void compare(const Session &a, const Session &b)
{
    CHECK(a.id == b.id && a.difficulty == b.difficulty);
    CHECK(a.placementRng == b.placementRng && a.targetingRng == b.targetingRng);
    CHECK(a.completedUtc == b.completedUtc);
    CHECK(a.game.phase() == b.game.phase() && a.game.currentTurn() == b.game.currentTurn()
        && a.game.winner() == b.game.winner());
    for (auto side : {PlayerSide::Human, PlayerSide::Computer}) {
        const auto *first = a.game.boardForOwner(side), *second = b.game.boardForOwner(side);
        CHECK(first->cellStates() == second->cellStates());
        for (const auto &definition : kFleetDefinitions) {
            const auto *s1 = first->shipOfType(definition.type), *s2 = second->shipOfType(definition.type);
            CHECK((s1 != nullptr) == (s2 != nullptr));
            if (s1 && s2) CHECK(s1->origin() == s2->origin() && s1->orientation() == s2->orientation());
        }
    }
    REQUIRE(a.game.shotCount() == b.game.shotCount());
    for (std::size_t i = 0; i < a.game.shotCount(); ++i) {
        const auto x = a.game.historyAt(i), y = b.game.historyAt(i);
        REQUIRE(x && y);
        CHECK(x->attacker == y->attacker && x->target == y->target
            && x->report.outcome == y->report.outcome);
    }
}

/** @brief Round-trip partial deployment and a pending AI turn; reject tampering. */
void testSessions()
{
    const auto path = QDir(root).filePath("session.json");
    auto partial = fixture(false);
    REQUIRE(partial.game.removeShip(PlayerSide::Human, ShipType::Destroyer));
    REQUIRE(saveSession(path, partial));
    auto loaded = loadSession(path);
    REQUIRE(loaded);
    compare(partial, *loaded);
    CHECK(!restartBattle(partial.game));

    auto active = fixture(true);
    REQUIRE(active.game.fire(PlayerSide::Human, {0,0}).accepted());
    const auto view = active.game.targetingView(PlayerSide::Computer);
    REQUIRE(view);
    const auto target = strategyFor(active.difficulty).selectTarget(*view, active.targetingRng);
    REQUIRE(target);
    REQUIRE(active.game.fire(PlayerSide::Computer, *target).accepted());
    REQUIRE(active.game.fire(PlayerSide::Human, {0,1}).accepted());
    REQUIRE(saveSession(path, active));
    loaded = loadSession(path);
    REQUIRE(loaded);
    compare(active, *loaded);
    REQUIRE(loaded->lastDecision);
    CHECK(loaded->lastDecision->target == *target);
    CHECK(loaded->lastDecision->before.cells == view->cells);
    const auto restart = restartBattle(active.game);
    REQUIRE(restart);
    CHECK(restart->shotCount() == 0 && restart->currentTurn() == PlayerSide::Human);
    for (auto side : {PlayerSide::Human, PlayerSide::Computer}) {
        for (const auto &def : kFleetDefinitions) {
            const auto *old = active.game.boardForOwner(side)->shipOfType(def.type);
            const auto *next = restart->boardForOwner(side)->shipOfType(def.type);
            REQUIRE(old && next);
            CHECK(old->origin() == next->origin() && old->orientation() == next->orientation());
        }
    }
    const auto good = readJson(path);
    REQUIRE(good);
    // Each corrupt candidate is independently derived from the valid save.
    const QList<QPair<QString, QJsonValue>> corrupt{
        {"schema", 99}, {"phase", 2}, {"id", QStringLiteral("invalid")},
        {"difficulty", QStringLiteral("extreme")}, {"targetingRng", QStringLiteral("1 2")},
        {"humanFleet", QJsonArray{QJsonArray{0,9,9,0}}},
        {"shots", QJsonArray{QJsonArray{1,0,0}}}, // Wrong first attacker.
        {"shots", QJsonArray{QJsonArray{0,0,0}, QJsonArray{1,0,0}, QJsonArray{0,0,0}}},
        {"shots", QJsonArray{QJsonArray{0,10,0}}},
        {"shots", QJsonArray{QJsonArray{0,0.5,0}}},
        {"shots", QJsonValue::Null}, {"computerFleet", QJsonArray{}},
        {"completedUtc", QStringLiteral("2026-01-01T00:00:00.000Z")}
    };
    for (const auto &entry : corrupt) {
        auto bad = *good;
        bad.insert(entry.first, entry.second);
        REQUIRE(writeJson(path, bad));
        CHECK(!loadSession(path));
    }
    QFile file(path);
    REQUIRE(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    REQUIRE(file.write("{broken") > 0); file.close();
    CHECK(!loadSession(path));
    REQUIRE(writeJson(path, *good));
    CHECK(!saveSession(QDir(root).filePath("missing/path.json"), active));
    CHECK(loadSession(path).has_value());
}

/** @brief Build a legal near-victory fixture: 16 human hits and 16 AI misses. */
std::pair<Session, Coordinate> nearVictory()
{
    auto session = fixture(true);
    std::vector<Coordinate> hits, misses;
    for (int r=0; r<kBoardRows; ++r) {
        for (int c=0; c<kBoardColumns; ++c) {
            Coordinate p{r,c};
            if (session.game.boardForOwner(PlayerSide::Computer)->shipAt(p)) hits.push_back(p);
            if (!session.game.boardForOwner(PlayerSide::Human)->shipAt(p)) misses.push_back(p);
        }
    }
    for (std::size_t i=0; i+1<hits.size(); ++i) {
        if (!session.game.fire(PlayerSide::Human,hits[i]).accepted()
            || !session.game.fire(PlayerSide::Computer,misses[i]).accepted()) std::abort();
    }
    return {session, hits.back()};
}

/** @brief Verify completed game persistence, deduplication, and atomic failures. */
void testHistory()
{
    auto [session, target] = nearVictory();
    REQUIRE(session.game.fire(PlayerSide::Human,target).accepted());
    REQUIRE(session.game.phase() == GamePhase::Finished);
    session.completedUtc = QDateTime::currentDateTimeUtc();
    const auto save = QDir(root).filePath("finished.json");
    REQUIRE(saveSession(save,session));
    const auto recovered = loadSession(save);
    REQUIRE(recovered);
    compare(session,*recovered);
    const auto path = QDir(root).filePath("history-unit.json");
    const auto match = completedMatch(session.game, session.difficulty, session.id);
    REQUIRE(match);
    CHECK(match->humanShots == 17 && match->computerShots == 16);
    REQUIRE(recordMatch(path,*match));
    REQUIRE(recordMatch(path,*match)); // Same match must not increment history.
    auto records = loadHistory(path);
    REQUIRE(records);
    CHECK(records->size() == 1);
    auto other = *match;
    other.id = newSessionId();
    other.winner = PlayerSide::Computer;
    other.humanShots = other.computerShots = 20;
    REQUIRE(recordMatch(path,other));
    records=loadHistory(path);
    REQUIRE(records);
    const auto stats=statistics(*records,Difficulty::Hard);
    CHECK(stats.games==2 && stats.wins==1 && stats.losses==1 && stats.winningShots==17);
    CHECK(statistics(*records,Difficulty::Easy).games==0);
    QLockFile lock(path + QStringLiteral(".lock"));
    REQUIRE(lock.tryLock(0));
    other.id = newSessionId();
    CHECK(!recordMatch(path,other));
    lock.unlock();
    CHECK(loadHistory(path)->size()==2);
    REQUIRE(writeJson(path, {{"format",QStringLiteral("unexpected")}}));
    CHECK(!recordMatch(path,other));
    CHECK(!loadHistory(path)); // Invalid prior history is never overwritten.
    CHECK(readJson(path)->value("format").toString()==QStringLiteral("unexpected"));
}

/** @brief Wait for a specific number of actual GUI log entries, bounded. */
void awaitMoves(QPlainTextEdit &log,int count)
{
    QElapsedTimer elapsed;
    elapsed.start();
    while(log.blockCount()<count && elapsed.elapsed()<4000) {
        QApplication::processEvents();
        QThread::msleep(1);
    }
    CHECK(log.blockCount()==count);
}

/** @brief Check pending-turn save/resume, unchanged boards, and same-fleet restart. */
void testLiveManagement()
{
    i18n::setLanguage(i18n::Language::English);
    MainWindow first(332,444,300);
    MainWindow second(986,987,300);
    first.show(); second.show();
    QApplication::processEvents();
    auto *hard = first.findChild<QAction *>("hardDifficultyAction");
    auto *autoPlace = first.findChild<QPushButton *>("autoPlaceButton");
    auto *start = first.findChild<QPushButton *>("startBattleButton");
    auto *enemy = first.findChild<BoardWidget *>("enemyBoard");
    auto *timer = first.findChild<QTimer *>("computerTurnTimer");
    auto *log = first.findChild<QPlainTextEdit *>("battleLog");
    auto *secondLog = second.findChild<QPlainTextEdit *>("battleLog");
    auto *secondTimer = second.findChild<QTimer *>("computerTurnTimer");
    auto *restart = second.findChild<QAction *>("restartAction");
    REQUIRE(hard && autoPlace && start && enemy && timer && log && secondLog && secondTimer && restart);
    CHECK(!restart->isEnabled());
    hard->trigger(); autoPlace->click(); start->click();
    clickCell(*enemy,{0,0});
    REQUIRE(timer->isActive());
    const auto path=QDir(root).filePath("live.json");
    REQUIRE(first.saveToFile(path));
    const auto pending=loadSession(path);
    REQUIRE(pending);
    CHECK(pending->game.currentTurn()==PlayerSide::Computer);
    CHECK(!first.resumeFromFile(QDir(root).filePath("nonexistent.json")));
    CHECK(timer->isActive());
    REQUIRE(second.resumeFromFile(path));
    REQUIRE(secondTimer->isActive());
    CHECK(secondLog->toPlainText()==log->toPlainText());
    CHECK(second.findChild<QAction *>("hardDifficultyAction")->isChecked());
    CHECK(second.findChild<QAction *>("heatmapAction")->isEnabled());
    awaitMoves(*log,2); awaitMoves(*secondLog,2);
    CHECK(log->toPlainText()==secondLog->toPlainText());
    const auto firstPath=QDir(root).filePath("first.json"), secondPath=QDir(root).filePath("second.json");
    REQUIRE(first.saveToFile(firstPath) && second.saveToFile(secondPath));
    const auto firstAfter=loadSession(firstPath), secondAfter=loadSession(secondPath);
    REQUIRE(firstAfter && secondAfter);
    compare(*firstAfter,*secondAfter);

    // The last Hard decision is available immediately when restoring a save.
    REQUIRE(second.resumeFromFile(secondPath));
    second.findChild<QAction *>("heatmapAction")->trigger();
    auto *heatmap=second.findChild<HeatmapDialog *>("heatmapDialog");
    auto *selector=heatmap->findChild<QComboBox *>("heatmapSnapshot");
    REQUIRE(selector);
    selector->setCurrentIndex(1);
    auto *grid=heatmap->findChild<QTableWidget *>("heatmapGrid");
    REQUIRE(grid);
    bool marked=false;
    for(int r=0;r<10;++r) for(int c=0;c<10;++c)
        marked=marked || grid->item(r,c)->text().contains('*');
    CHECK(marked);
    heatmap->close();
    // Real restart action and localized discard confirmation.
    bool cancelled=false;
    QTimer::singleShot(0,[&] {
        if(auto *message=qobject_cast<QMessageBox *>(QApplication::activeModalWidget())){
            cancelled=true;message->button(QMessageBox::No)->click();
        }
    });
    restart->trigger();
    CHECK(cancelled && secondLog->toPlainText()==log->toPlainText());
    QTimer::singleShot(0,[] {
        if(auto *message=qobject_cast<QMessageBox *>(QApplication::activeModalWidget()))
            message->button(QMessageBox::Yes)->click();
    });
    restart->trigger();
    CHECK(secondLog->toPlainText().isEmpty() && !secondTimer->isActive());
    REQUIRE(second.saveToFile(secondPath));
    const auto fresh=loadSession(secondPath);
    REQUIRE(fresh);
    CHECK(fresh->id!=secondAfter->id && fresh->game.shotCount()==0 && fresh->difficulty==Difficulty::Hard);
    for(auto side:{PlayerSide::Human,PlayerSide::Computer}) {
        for(const auto &def:kFleetDefinitions) {
            const auto *before=secondAfter->game.boardForOwner(side)->shipOfType(def.type);
            const auto *after=fresh->game.boardForOwner(side)->shipOfType(def.type);
            REQUIRE(before && after);
            CHECK(before->origin()==after->origin() && before->orientation()==after->orientation());
        }
    }
}

/** @brief Drive the actual Save and Resume menu dialogs, not just path APIs. */
void testFileMenus()
{
    MainWindow source(91,92,0), destination(93,94,0);
    source.show(); destination.show();
    QApplication::processEvents();
    source.findChild<QPushButton *>("autoPlaceButton")->click();
    auto *own = source.findChild<BoardWidget *>("humanBoard");
    auto *restored = destination.findChild<BoardWidget *>("humanBoard");
    REQUIRE(own && restored);
    const auto cells = snapshot(*own);
    const auto path = QDir(root).filePath("menu-checkpoint.json");
    bool saveDialog = false;
    QTimer::singleShot(0,[&] {
        auto *dialog=qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
        if (!dialog) return;
        saveDialog = dialog->acceptMode() == QFileDialog::AcceptSave;
        dialog->selectFile(path);
        QMetaObject::invokeMethod(dialog, "accept", Qt::DirectConnection);
    });
    source.findChild<QAction *>("saveAction")->trigger();
    REQUIRE(saveDialog && QFile::exists(path));
    bool resumeDialog=false;
    QTimer::singleShot(0,[&] {
        auto *dialog=qobject_cast<QFileDialog *>(QApplication::activeModalWidget());
        if (!dialog) return;
        resumeDialog = dialog->acceptMode() == QFileDialog::AcceptOpen;
        dialog->selectFile(path);
        QMetaObject::invokeMethod(dialog, "accept", Qt::DirectConnection);
    });
    destination.findChild<QAction *>("resumeAction")->trigger();
    CHECK(resumeDialog && snapshot(*restored) == cells);
    CHECK(destination.findChild<QPushButton *>("startBattleButton")->isEnabled());
}

/** @brief Exercise actual game completion, persistence, history dialog and language. */
void testCompletedGui()
{
    REQUIRE(preferences::saveDifficulty(Difficulty::Easy));
    MainWindow window(11,12,0,nullptr,true);
    window.show(); QApplication::processEvents();
    CHECK(window.findChild<QAction *>("easyDifficultyAction")->isChecked());
    window.findChild<QAction *>("mediumDifficultyAction")->trigger();
    CHECK(preferences::loadDifficulty()==Difficulty::Medium);
    auto [session, target] = nearVictory();
    const auto path=QDir(root).filePath("near-victory.json");
    REQUIRE(saveSession(path,session));
    REQUIRE(window.resumeFromFile(path));
    CHECK(window.findChild<QAction *>("hardDifficultyAction")->isChecked());
    CHECK(preferences::loadDifficulty()==Difficulty::Medium); // Resume is not preference selection.
    auto *enemy=window.findChild<BoardWidget *>("enemyBoard");
    REQUIRE(enemy);
    clickCell(*enemy,target);
    auto records=loadHistory(preferences::historyPath());
    REQUIRE(records);
    CHECK(records->size()==1 && records->first().winner==PlayerSide::Human);
    CHECK(records->first().humanShots==17 && records->first().difficulty==Difficulty::Hard);
    REQUIRE(window.saveToFile(path));
    REQUIRE(window.resumeFromFile(path));
    records=loadHistory(preferences::historyPath());
    REQUIRE(records);
    CHECK(records->size()==1);
    // A real Turkish history dialog verifies translated titles and values.
    window.findChild<QAction *>("turkishLanguageAction")->trigger();
    bool shown=false;
    QTimer::singleShot(0,[&] {
        auto *dialog=qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if(!dialog) return;
        auto *table=dialog->findChild<QTableWidget *>("historyRecords");
        auto *summary=dialog->findChild<QTableWidget *>("historySummary");
        shown=dialog->windowTitle()==QStringLiteral("Oyun Geçmişi ve İstatistikler")
            && table && table->rowCount()==1 && table->item(0,2)->text()==QStringLiteral("Zafer")
            && summary && summary->item(2,1)->text()==QStringLiteral("1");
        if (!snapshotPath.isEmpty()) CHECK(dialog->grab().save(snapshotPath));
        dialog->reject();
    });
    window.findChild<QAction *>("historyAction")->trigger();
    CHECK(shown);
    i18n::setLanguage(i18n::Language::English);
}

} // namespace

/** @brief Run isolated storage and GUI integration tests using a temporary directory. */
int main(int argc,char **argv)
{
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc,argv);
    app.setQuitOnLastWindowClosed(false);
    QTemporaryDir temporary;
    if(!temporary.isValid()) return EXIT_FAILURE;
    root=temporary.path();
    QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,root);
    const auto arguments=app.arguments();
    if(arguments.size()==3 && arguments[1]=="--snapshot") snapshotPath=arguments[2];
    else if(arguments.size()!=1) return EXIT_FAILURE;
    Runner runner;
    runner.runCase("stage11.session_roundtrip",testSessions);
    runner.runCase("stage11.history",testHistory);
    runner.runCase("stage11.live_management",testLiveManagement);
    runner.runCase("stage11.file_menus",testFileMenus);
    runner.runCase("stage11.completed_gui",testCompletedGui);
    const auto result=runner.summary();
    std::cout<<"Stage 11 management summary: "<<result.cases<<" cases, "
        <<result.failedCases<<" failed cases, "<<result.checks<<" checks, "<<result.failures<<" failures\n";
    return result.failures==0 && result.failedCases==0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
