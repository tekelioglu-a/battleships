#include "historydialog.h"
#include "localization.h"
#include "windowfit.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

using namespace battleships;
using namespace battleships::persistence;

namespace {

/** @brief Construct a consistent read-only table with stretching headers. */
QTableWidget *makeTable(int rows, const QStringList &headers, QWidget *parent)
{
    auto *table = new QTableWidget(rows, static_cast<int>(headers.size()), parent);
    table->setHorizontalHeaderLabels(headers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->hide();
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    return table;
}

/** @brief Add a localized non-editable value to one cell. */
void put(QTableWidget *table, int row, int column, const QString &value)
{
    auto *item = new QTableWidgetItem(value);
    item->setTextAlignment(Qt::AlignCenter);
    table->setItem(row, column, item);
}

} // namespace

void showHistoryDialog(QWidget *parent, const QList<MatchRecord> &matches)
{
    QDialog dialog(parent);
    dialog.setObjectName(QStringLiteral("historyDialog"));
    dialog.setWindowTitle(i18n::text("history.title"));
    auto *layout = new QVBoxLayout(&dialog);
    const QLocale locale(i18n::currentLanguage() == i18n::Language::Turkish
        ? QLocale::Turkish : QLocale::English);
    const auto na = i18n::text("history.na");
    auto *summary = makeTable(3, {i18n::text("history.difficulty"), i18n::text("history.games"),
        i18n::text("history.wins"), i18n::text("history.losses"), i18n::text("history.win_rate"),
        i18n::text("history.avg_winning_shots")}, &dialog);
    summary->setObjectName(QStringLiteral("historySummary"));
    int row = 0;
    for (const auto level : {Difficulty::Easy, Difficulty::Medium, Difficulty::Hard}) {
        const auto count = statistics(matches, level);
        put(summary, row, 0, i18n::difficultyName(level));
        put(summary, row, 1, QString::number(count.games));
        put(summary, row, 2, QString::number(count.wins));
        put(summary, row, 3, QString::number(count.losses));
        put(summary, row, 4, count.games ? locale.toString(100.0 * count.wins / count.games, 'f', 1)
            + QStringLiteral("%") : na);
        put(summary, row, 5, count.wins
            ? locale.toString(static_cast<double>(count.winningShots) / count.wins, 'f', 1) : na);
        ++row;
    }
    summary->setMinimumHeight(105);
    // Size columns to captions; the built-in scrollbar preserves access on VGA.
    summary->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    layout->addWidget(summary, 1);
    auto *records = makeTable(static_cast<int>(matches.size()), {i18n::text("history.completed"),
        i18n::text("history.difficulty"), i18n::text("history.result"),
        i18n::text("history.human_shots"), i18n::text("history.computer_shots")}, &dialog);
    records->setObjectName(QStringLiteral("historyRecords"));
    records->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    for (qsizetype i = 0; i < matches.size(); ++i) {
        const auto &record = matches.at(matches.size() - i - 1);
        const auto r = static_cast<int>(i);
        put(records, r, 0, locale.toString(record.completedUtc.toLocalTime(), QLocale::ShortFormat));
        put(records, r, 1, i18n::difficultyName(record.difficulty));
        put(records, r, 2, i18n::text(record.winner == PlayerSide::Human ? "history.victory" : "history.defeat"));
        put(records, r, 3, QString::number(record.humanShots));
        put(records, r, 4, QString::number(record.computerShots));
    }
    layout->addWidget(records, 3);
    if (matches.isEmpty()) layout->addWidget(new QLabel(i18n::text("history.empty"), &dialog));
    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    buttons->button(QDialogButtonBox::Close)->setText(i18n::text("common.close"));
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    visual::fitToAvailableScreen(dialog, QSize(850, 500));
    dialog.exec();
}
