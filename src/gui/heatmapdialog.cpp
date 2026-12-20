#include "heatmapdialog.h"
#include "boardwidget.h"

#include <QAbstractItemView>
#include <QColor>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFont>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <numeric>

using namespace battleships;

namespace {

/**
 * @brief Map a numerical count to a low-to-high blue colour ramp.
 * @param value Displayed nonnegative placement count.
 * @param maximum Largest displayed count among unknown squares.
 * @return Interpolated light-to-dark blue, with zero shown at the low end.
 */
QColor scoreColor(int value, int maximum)
{
    // Avoid division by zero when no compatible hypothesis exists. Using
    // the same interpolation for every cell makes the colours comparable.
    const double t = maximum > 0 ? static_cast<double>(value) / maximum : 0.0;
    const QColor low(232, 244, 251), high(15, 76, 129);
    const auto blend = [t](int a, int b) { return static_cast<int>(a + (b - a) * t); };
    return QColor(blend(low.red(), high.red()), blend(low.green(), high.green()),
                  blend(low.blue(), high.blue()));
}

/**
 * @brief Choose black or white text by background relative luminance.
 * @param background Cell fill colour.
 * @return The higher-contrast black/white text colour.
 */
QColor contrastingText(const QColor &background)
{
    const auto linear = [](double component) {
        return component <= 0.04045 ? component / 12.92
            : std::pow((component + 0.055) / 1.055, 2.4);
    };
    const double luminance = 0.2126 * linear(background.redF())
        + 0.7152 * linear(background.greenF()) + 0.0722 * linear(background.blueF());
    return luminance > 0.179 ? QColor(Qt::black) : QColor(Qt::white);
}

} // namespace

/*
 * Build a modeless dialog independent of the game boards. Native layouts
 * respect platform font scaling, and the numbers convey the same information
 * as the colour ramp for users who cannot distinguish colours.
 */
HeatmapDialog::HeatmapDialog(QWidget *parent)
    : QDialog(parent)
{
    setObjectName(QStringLiteral("heatmapDialog"));
    setWindowTitle(tr("Hard AI — targeting heatmap"));
    setModal(false);
    resize(610, 665);
    setMinimumSize(480, 500);
    auto *page = new QVBoxLayout(this);
    auto *controls = new QHBoxLayout;
    snapshotSelector_ = new QComboBox(this);
    snapshotSelector_->setObjectName(QStringLiteral("heatmapSnapshot"));
    snapshotSelector_->setAccessibleName(tr("Observation time"));
    snapshotSelector_->addItem(tr("Current observations"));
    snapshotSelector_->addItem(tr("Last computer decision"));
    scoreSelector_ = new QComboBox(this);
    scoreSelector_->setObjectName(QStringLiteral("heatmapScoreMode"));
    scoreSelector_->setAccessibleName(tr("Score map"));
    scoreSelector_->addItem(tr("Active targeting score"));
    scoreSelector_->addItem(tr("All compatible placements"));
    scoreSelector_->addItem(tr("Hit-supporting placements"));
    controls->addWidget(snapshotSelector_, 1);
    controls->addWidget(scoreSelector_, 1);
    page->addLayout(controls);

    modeLabel_ = new QLabel(this);
    modeLabel_->setObjectName(QStringLiteral("heatmapMode"));
    modeLabel_->setWordWrap(true);
    summaryLabel_ = new QLabel(this);
    summaryLabel_->setObjectName(QStringLiteral("heatmapSummary"));
    summaryLabel_->setWordWrap(true);
    selectionLabel_ = new QLabel(this);
    selectionLabel_->setObjectName(QStringLiteral("heatmapSelection"));
    selectionLabel_->setWordWrap(true);
    page->addWidget(modeLabel_);
    page->addWidget(summaryLabel_);
    page->addWidget(selectionLabel_);

    // Use one cell per real coordinate; no editable or game-action cells.
    grid_ = new QTableWidget(kBoardRows, kBoardColumns, this);
    grid_->setObjectName(QStringLiteral("heatmapGrid"));
    grid_->setAccessibleName(tr("Computer public placement counts"));
    grid_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    grid_->setSelectionMode(QAbstractItemView::NoSelection);
    grid_->setFocusPolicy(Qt::NoFocus);
    grid_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    grid_->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    for (int row = 0; row < kBoardRows; ++row) {
        grid_->setVerticalHeaderItem(row, new QTableWidgetItem(QString(QChar(u'A' + row))));
        for (int col = 0; col < kBoardColumns; ++col) {
            if (row == 0) {
                grid_->setHorizontalHeaderItem(col, new QTableWidgetItem(QString::number(col + 1)));
            }
            auto *item = new QTableWidgetItem;
            item->setTextAlignment(Qt::AlignCenter);
            item->setFlags(Qt::ItemIsEnabled);
            grid_->setItem(row, col, item);
        }
    }
    page->addWidget(grid_, 1);

    // Current maximum is printed next to the same ramp used for the cells.
    auto *scale = new QHBoxLayout;
    scaleLabel_ = new QLabel(this);
    scaleLabel_->setObjectName(QStringLiteral("heatmapScale"));
    auto *ramp = new QLabel(this);
    ramp->setFixedHeight(14);
    ramp->setStyleSheet(QStringLiteral(
        "background: qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #e8f4fb,stop:1 #0f4c81);"
        "border: 1px solid #9caebc;"));
    scale->addWidget(new QLabel(tr("Lower likelihood"), this));
    scale->addWidget(ramp, 1);
    scale->addWidget(new QLabel(tr("Higher likelihood"), this));
    scale->addWidget(scaleLabel_);
    page->addLayout(scale);
    auto *legend = new QLabel(tr("M = miss   H = hit   S = sunk   * = actual selected target\n"
        "Numbers are placement counts, not exact probabilities. Based only on the computer's public shots."), this);
    legend->setWordWrap(true);
    page->addWidget(legend);
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::close);
    page->addWidget(buttons);
    connect(snapshotSelector_, &QComboBox::currentIndexChanged, this, &HeatmapDialog::refresh);
    connect(scoreSelector_, &QComboBox::currentIndexChanged, this, &HeatmapDialog::refresh);
    clearGrid();
}

void HeatmapDialog::setObservations(const TargetingView &view)
{
    current_ = view; // Copy public observations; never retain an engine reference.
    if (isVisible() && snapshotSelector_->currentIndex() == 0) {
        refresh();
    }
}

void HeatmapDialog::recordDecision(const TargetingView &before, Coordinate target)
{
    last_ = Decision{before, target};
    if (isVisible() && snapshotSelector_->currentIndex() == 1) {
        refresh();
    }
}

void HeatmapDialog::clearObservations()
{
    current_.reset();
    last_.reset();
    // No stale pre-shot observation survives a new game.
    const QSignalBlocker snapshotBlock(snapshotSelector_);
    const QSignalBlocker scoreBlock(scoreSelector_);
    snapshotSelector_->setCurrentIndex(0);
    scoreSelector_->setCurrentIndex(0);
    clearGrid();
    close();
}

void HeatmapDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    refresh();
}

/*
 * Empty state uses neutral cells, never stale numbers. This can occur when
 * Last computer decision is selected before its first accepted shot.
 */
void HeatmapDialog::clearGrid()
{
    modeLabel_->setText(tr("No observation available."));
    summaryLabel_->clear();
    selectionLabel_->clear();
    scaleLabel_->setText(tr("0–0"));
    for (int row = 0; row < kBoardRows; ++row) {
        for (int col = 0; col < kBoardColumns; ++col) {
            auto *item = grid_->item(row, col);
            item->setText(QStringLiteral("—"));
            item->setBackground(QColor(239, 241, 243));
            item->setForeground(QColor(64, 74, 86));
            item->setToolTip(QString());
            QFont font = item->font();
            font.setBold(false);
            item->setFont(font);
        }
    }
}

/*
 * Use the exact placement model and mode-selection method that Hard uses to
 * make its decisions. The displayed scale is normalized only for colour;
 * the numerical cells remain exact, unnormalized integer counts.
 */
void HeatmapDialog::refresh()
{
    const bool showLast = snapshotSelector_->currentIndex() == 1;
    const TargetingView *view = showLast
        ? (last_ ? &last_->before : nullptr)
        : (current_ ? &*current_ : nullptr);
    if (!view) {
        clearGrid();
        return;
    }
    const auto analysis = PlacementStrategy{}.scorePlacements(*view);
    const auto &active = analysis.activeScores();
    const TargetScores &display = scoreSelector_->currentIndex() == 1 ? analysis.all
        : scoreSelector_->currentIndex() == 2 ? analysis.followingHit : active;

    modeLabel_->setText(analysis.usesHitSupport()
        ? tr("Hard decision rule: maximize hit-supporting placement counts.")
        : tr("Hard decision rule: maximize all compatible placement counts."));
    const int total = std::accumulate(analysis.compatiblePlacements.begin(),
                                      analysis.compatiblePlacements.end(), 0);
    const int hitTotal = std::accumulate(analysis.hitSupportingPlacements.begin(),
                                         analysis.hitSupportingPlacements.end(), 0);
    summaryLabel_->setText(tr("Compatible placements: %1   |   Hit-supporting placements: %2").arg(total).arg(hitTotal));
    if (showLast && last_->target.isValid()) {
        const auto p = last_->target;
        selectionLabel_->setText(tr("Actual selected target: %1   |   Active score: %2")
            .arg(BoardWidget::coordinateLabel(p)).arg(active[p.row][p.column]));
    } else {
        selectionLabel_->setText(tr("Current public observations (no predicted random tie-break)."));
    }

    int maximum = 0;
    for (int row = 0; row < kBoardRows; ++row) {
        for (int col = 0; col < kBoardColumns; ++col) {
            if (view->cells[row][col] == TargetCellState::Unknown) {
                maximum = std::max(maximum, display[row][col]);
            }
        }
    }
    scaleLabel_->setText(tr("0–%1").arg(maximum));

    for (int row = 0; row < kBoardRows; ++row) {
        for (int col = 0; col < kBoardColumns; ++col) {
            auto *item = grid_->item(row, col);
            QFont font = item->font();
            font.setBold(false);
            const auto state = view->cells[row][col];
            const Coordinate p{row, col};
            const auto coordinate = BoardWidget::coordinateLabel(p);
            if (state == TargetCellState::Unknown) {
                const int n = display[row][col];
                const bool chosen = showLast && last_->target == p;
                item->setText(QString::number(n) + (chosen ? QStringLiteral(" *") : QString()));
                const auto background = scoreColor(n, maximum);
                item->setBackground(background);
                item->setForeground(contrastingText(background));
                font.setBold(chosen || (maximum > 0 && n == maximum));
                item->setToolTip(tr("%1 — All: %2; hit-supported: %3; active: %4")
                    .arg(coordinate).arg(analysis.all[row][col])
                    .arg(analysis.followingHit[row][col]).arg(active[row][col]));
            } else {
                // Tested cells have no score; labels remain legible in a
                // neutral/shot palette distinct from the blue likelihood ramp.
                const bool missed = state == TargetCellState::Miss;
                const bool hit = state == TargetCellState::Hit;
                item->setText(missed ? QStringLiteral("M") : hit ? QStringLiteral("H") : QStringLiteral("S"));
                item->setBackground(missed ? QColor(225, 229, 233) : hit ? QColor(255, 214, 150) : QColor(175, 58, 68));
                item->setForeground(!missed && !hit ? QColor(Qt::white) : QColor(40, 43, 48));
                item->setToolTip(tr("%1 — Already targeted").arg(coordinate));
                font.setBold(true);
            }
            item->setFont(font);
        }
    }
}
