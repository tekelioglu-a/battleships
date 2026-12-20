#ifndef BATTLESHIPS_HISTORYDIALOG_H
#define BATTLESHIPS_HISTORYDIALOG_H

#include "history.h"
class QWidget;

/**
 * @brief Show a read-only, localized history and statistics dialog.
 * @param parent Owning window.
 * @param matches Validated completed records, oldest insertion first.
 */
void showHistoryDialog(QWidget *parent, const QList<battleships::persistence::MatchRecord> &matches);

#endif
