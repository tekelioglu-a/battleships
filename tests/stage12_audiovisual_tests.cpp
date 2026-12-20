#include "mainwindow.h"
#include "gui_test_support.h"
#include "test_support.h"
#include "visualassets.h"
#include "soundmanager.h"
#include "fleetstrip.h"
#include "preferences.h"
#include "localization.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QElapsedTimer>
#include <QFile>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSlider>
#include <QTemporaryDir>
#include <QTimer>
#include <QThread>
#include <QtEndian>
#include <iostream>
#include <vector>
#include <algorithm>

namespace {
using namespace battleships;
using namespace battleships::tests;
using namespace battleships::visual;
using Cue = SoundManager::Cue;
QString root, previewPath;

/** @brief Service Qt's event loop without changing production timers. */
void pump(int milliseconds)
{
    QElapsedTimer timer;
    timer.start();
    do {
        QApplication::processEvents();
        QThread::msleep(5);
    } while (timer.elapsed() < milliseconds);
    QApplication::processEvents();
}

/** @brief Verify every embedded original PNG and PCM WAV, independent of hardware. */
void testAssets()
{
    initializeResources();
    CHECK(!oceanPixmap().isNull());
    for (const auto &def : kFleetDefinitions) {
        const auto &ship = shipPixmap(def.type);
        const auto &sunk = shipPixmap(def.type, true);
        REQUIRE(!ship.isNull() && !sunk.isNull());
        CHECK(ship.width() == def.length*ship.height());
        CHECK(ship.toImage().pixelColor(0,0).alpha() == 0);
        CHECK(ship.toImage() != sunk.toImage());
    }
    CHECK(shipPixmap(ShipType::Cruiser).toImage() != shipPixmap(ShipType::Submarine).toImage());
    for (auto kind : {Sprite::Impact, Sprite::Splash, Sprite::Smoke}) CHECK(!effectPixmap(kind).isNull());
    for (auto name : {"cannon","splash","explosion","sinking","sonar","placement","invalid","victory","defeat","ocean"}) {
        QFile file(QStringLiteral(":/av/sounds/%1.wav").arg(QString::fromLatin1(name)));
        REQUIRE(file.open(QIODevice::ReadOnly));
        const auto wav = file.readAll();
        REQUIRE(wav.size() >= 44 && wav.mid(0,4) == "RIFF" && wav.mid(8,4) == "WAVE");
        CHECK(wav.mid(12,4) == "fmt " && wav.mid(36,4) == "data");
        CHECK(qFromLittleEndian<quint16>(wav.constData()+20) == 1);
        CHECK(qFromLittleEndian<quint16>(wav.constData()+22) == 1);
        CHECK(qFromLittleEndian<quint32>(wav.constData()+24) == 44100);
        CHECK(qFromLittleEndian<quint16>(wav.constData()+34) == 16);
        CHECK(qFromLittleEndian<quint32>(wav.constData()+40) == static_cast<quint32>(wav.size()-44));
        CHECK(std::any_of(wav.begin()+44,wav.end(), [](char c){return c != 0;}));
    }
}

/** @brief Validate nonblocking animation duration, cancellation and accepted-only effects. */
void testEffects()
{
    BoardWidget board;
    board.resize(440,440);
    board.show();
    board.setTargetingView({});
    board.showShot({0,0}, ShotOutcome::AlreadyTargeted);
    CHECK(board.activeEffectCount() == 0);
    board.showShot({0,0}, ShotOutcome::Miss);
    CHECK(board.activeEffectCount() == 1);
    const auto early = renderBoard(board);
    pump(300);
    CHECK(renderBoard(board) != early);
    CHECK(board.activeEffectCount() == 1);
    pump(400);
    CHECK(board.activeEffectCount() == 0);
    board.showShot({1,1}, ShotOutcome::Hit);
    board.animateResult(true);
    CHECK(board.activeEffectCount() == 2);
    board.setAnimationsEnabled(false);
    CHECK(board.activeEffectCount() == 0);
    board.showShot({2,2}, ShotOutcome::Sunk);
    board.animateResult(false);
    CHECK(board.activeEffectCount() == 0);
    board.setAnimationsEnabled(true);
    for (int i=0; i<100; ++i) board.showShot({i/10,i%10},ShotOutcome::Hit);
    CHECK(board.activeEffectCount() == 12);
    board.clearInteraction();
    CHECK(board.activeEffectCount() == 0);
    pump(100);
    CHECK(board.activeEffectCount() == 0);
}

/** @brief Verify real event routing even if Qt cannot open an audio device. */
void testSound()
{
    SoundManager sound;
    std::vector<Cue> cues;
    QObject::connect(&sound,&SoundManager::cueRequested,&sound,[&](Cue cue){cues.push_back(cue);});
    sound.setPreferences({true,70,false,true});
    sound.acceptedShot(ShotOutcome::AlreadyTargeted,{},true);
    CHECK(cues.empty());
    sound.acceptedShot(ShotOutcome::Miss,{},true);
    CHECK(cues == std::vector<Cue>{Cue::Cannon});
    pump(300);
    CHECK(cues == std::vector<Cue>{Cue::Cannon,Cue::Splash});
    pump(300);
    CHECK(cues == std::vector<Cue>{Cue::Cannon,Cue::Splash,Cue::Sonar});
    cues.clear();
    sound.acceptedShot(ShotOutcome::Sunk,PlayerSide::Human,false);
    pump(750);
    CHECK(cues == std::vector<Cue>{Cue::Cannon,Cue::Sinking,Cue::Victory});
    cues.clear();
    sound.acceptedShot(ShotOutcome::Sunk,PlayerSide::Computer,false);
    pump(750);
    CHECK(cues == std::vector<Cue>{Cue::Cannon,Cue::Sinking,Cue::Defeat});
    cues.clear();
    sound.acceptedShot(ShotOutcome::Hit,{},false);
    sound.clearTransient();
    pump(300);
    CHECK(cues == std::vector<Cue>{Cue::Cannon});
    cues.clear();
    sound.setPreferences({true,0,true,true});
    sound.play(Cue::Placement);
    CHECK(cues.empty());
    sound.setPreferences({true,40,false,true});
    sound.setSuspended(true);
    sound.play(Cue::Placement);
    CHECK(cues.empty());
    sound.setSuspended(false);
    sound.play(Cue::Placement);
    CHECK(cues == std::vector<Cue>{Cue::Placement});
    sound.shutdown();
    sound.play(Cue::Invalid);
    CHECK(cues.size() == 1);
}

/** @brief Use the real translated settings dialog and confirm persistence. */
void testPreferences()
{
    REQUIRE(preferences::saveAudioVisual({false,70,false,true}));
    MainWindow window(11,22,0,nullptr,true);
    window.show();
    auto *action = window.findChild<QAction *>("audioVisualAction");
    REQUIRE(action && action->isEnabled());
    bool seen = false;
    QTimer::singleShot(0,&window,[&] {
        auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
        if (!dialog) return;
        auto *animations = dialog->findChild<QCheckBox *>("animationsEnabled");
        auto *sound = dialog->findChild<QCheckBox *>("soundEnabled");
        auto *volume = dialog->findChild<QSlider *>("masterVolume");
        auto *ambient = dialog->findChild<QCheckBox *>("ambientEnabled");
        seen = animations && sound && volume && ambient;
        if (seen) {
            sound->setChecked(true);
            volume->setValue(37);
            ambient->setChecked(true);
            sound->setChecked(false);
            animations->setChecked(false);
        }
        dialog->accept();
    });
    action->trigger();
    REQUIRE(seen);
    const auto stored = preferences::loadAudioVisual();
    CHECK(!stored.sound && stored.volume == 37 && stored.ambient && !stored.animations);
    auto *board = window.findChild<BoardWidget *>("humanBoard");
    REQUIRE(board);
    board->animatePlacement({0,0});
    CHECK(board->activeEffectCount() == 0);
    QTimer::singleShot(0,&window,[] {
        if (auto *dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget())) {
            dialog->findChild<QCheckBox *>("animationsEnabled")->setChecked(true);
            dialog->reject();
        }
    });
    action->trigger();
    CHECK(!preferences::loadAudioVisual().animations);
    MainWindow reopened(11,22,0,nullptr,true);
    auto *other = reopened.findChild<BoardWidget *>("humanBoard");
    REQUIRE(other);
    other->animateResult(true);
    CHECK(other->activeEffectCount() == 0);
    REQUIRE(preferences::saveAudioVisual({false,70,false,true}));
}

/** @brief Verify seeded combat is identical with and without presentation effects. */
void testCombat()
{
    MainWindow animated(62,123,0), quiet(62,123,0);
    animated.show(); quiet.show();
    auto *a = animated.findChild<BoardWidget *>("enemyBoard");
    auto *b = quiet.findChild<BoardWidget *>("enemyBoard");
    auto *own = animated.findChild<BoardWidget *>("humanBoard");
    auto *strip = animated.findChild<FleetStrip *>("enemyFleetStrip");
    auto *friendly = animated.findChild<FleetStrip *>("humanFleetStrip");
    REQUIRE(a && b && own && strip && friendly);
    for (auto status : strip->statuses()) CHECK(status == FleetStrip::Status::Public);
    for (auto status : friendly->statuses()) CHECK(status == FleetStrip::Status::Available);
    animated.findChild<QPushButton *>("autoPlaceButton")->click();
    quiet.findChild<QPushButton *>("autoPlaceButton")->click();
    CHECK(own->activeEffectCount() == 5);
    for (auto status : friendly->statuses()) CHECK(status == FleetStrip::Status::Placed);
    quiet.findChild<BoardWidget *>("humanBoard")->setAnimationsEnabled(false);
    b->setAnimationsEnabled(false);
    animated.findChild<QPushButton *>("startBattleButton")->click();
    quiet.findChild<QPushButton *>("startBattleButton")->click();
    CHECK(a->visibleShipCount() == 0 && b->visibleShipCount() == 0);
    CHECK(own->activeEffectCount() == 0);
    auto *logA = animated.findChild<QPlainTextEdit *>("battleLog");
    auto *logB = quiet.findChild<QPlainTextEdit *>("battleLog");
    REQUIRE(logA && logB);
    for (int i=0;i<14;++i) {
        const Coordinate coord{i/10,i%10};
        clickCell(*a,coord); clickCell(*b,coord);
        pump(15);
        CHECK(logA->toPlainText() == logB->toPlainText());
        CHECK(snapshot(*a)==snapshot(*b));
    }
    CHECK(logA->blockCount()==28);
    CHECK(a->activeEffectCount() > 0 && b->activeEffectCount() == 0);
    const auto fileA = root + "/animated.json", fileB = root + "/quiet.json";
    REQUIRE(animated.saveToFile(fileA) && quiet.saveToFile(fileB));
    const auto x = persistence::loadSession(fileA), y = persistence::loadSession(fileB);
    REQUIRE(x && y);
    CHECK(x->placementRng==y->placementRng && x->targetingRng==y->targetingRng);
    CHECK(x->game.shotCount()==y->game.shotCount());
    if (!previewPath.isEmpty()) {
        pump(1200); // Capture the stable board after the last transient effect.
        CHECK(animated.grab().save(previewPath));
    }
    REQUIRE(animated.resumeFromFile(fileA));
    CHECK(a->activeEffectCount()==0 && own->activeEffectCount()==0);
    CHECK(logA->toPlainText()==logB->toPlainText());
}

/** @brief Complete a legal near-victory game through the real mouse controller,
 * and verify result animation and public fleet status survive the final reveal. */
void testFinalReveal()
{
    persistence::Session session;
    session.id = persistence::newSessionId();
    session.difficulty = Difficulty::Easy;
    session.placementRng.seed(31);
    session.targetingRng.seed(32);
    REQUIRE(session.game.autoDeployFleet(PlayerSide::Human,session.placementRng));
    REQUIRE(session.game.autoDeployFleet(PlayerSide::Computer,session.placementRng));
    REQUIRE(session.game.startBattle() == StartResult::Started);
    std::vector<Coordinate> hits, misses;
    for (int r=0;r<kBoardRows;++r) for (int c=0;c<kBoardColumns;++c) {
        const Coordinate p{r,c};
        if (session.game.boardForOwner(PlayerSide::Computer)->shipAt(p)) hits.push_back(p);
        if (!session.game.boardForOwner(PlayerSide::Human)->shipAt(p)) misses.push_back(p);
    }
    REQUIRE(hits.size()==17 && misses.size()==83);
    for (std::size_t i=0;i+1<hits.size();++i) {
        REQUIRE(session.game.fire(PlayerSide::Human,hits[i]).accepted());
        REQUIRE(session.game.fire(PlayerSide::Computer,misses[i]).accepted());
    }
    const auto path = root + "/near-win.json";
    REQUIRE(persistence::saveSession(path,session));
    MainWindow window(9,10,0);
    window.show();
    REQUIRE(window.resumeFromFile(path));
    auto *enemy = window.findChild<BoardWidget *>("enemyBoard");
    auto *own = window.findChild<BoardWidget *>("humanBoard");
    auto *fleet = window.findChild<FleetStrip *>("enemyFleetStrip");
    REQUIRE(enemy && own && fleet);
    CHECK(enemy->visibleShipCount()==4 && enemy->activeEffectCount()==0);
    clickCell(*enemy,hits.back());
    CHECK(enemy->visibleShipCount()==5 && enemy->activeEffectCount()==1);
    CHECK(own->activeEffectCount()==1);
    for (auto status : fleet->statuses()) CHECK(status==FleetStrip::Status::Sunk);
    REQUIRE(window.saveToFile(path));
    const auto final = persistence::loadSession(path);
    REQUIRE(final);
    CHECK(final->game.winner()==PlayerSide::Human && final->game.shotCount()==33);
    pump(1250);
    CHECK(own->activeEffectCount()==0 && enemy->activeEffectCount()==0);
}
} // namespace

int main(int argc,char **argv)
{
    QApplication app(argc,argv);
    QTemporaryDir temporary;
    if (!temporary.isValid()) return 1;
    root=temporary.path();
    QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,root);
    if (argc==3 && QString::fromLocal8Bit(argv[1])=="--snapshot") previewPath=QString::fromLocal8Bit(argv[2]);
    i18n::setLanguage(i18n::Language::English);
    Runner runner;
    runner.runCase("embedded images and WAV assets",testAssets);
    runner.runCase("nonblocking, bounded and cancellable visual effects",testEffects);
    runner.runCase("accepted cue routing, mute and cancellation",testSound);
    runner.runCase("preferences dialog, cancellation and persistence",testPreferences);
    runner.runCase("deterministic combat with and without effects",testCombat);
    runner.runCase("final reveal and result animation",testFinalReveal);
    const auto result=runner.summary();
    std::cout << result.cases << " cases; " << result.checks << " checks; " << result.failures << " failures\n";
    return result.failures ? 1 : 0;
}
