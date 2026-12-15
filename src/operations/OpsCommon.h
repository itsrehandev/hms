// OpsCommon.h  -  Small UI helpers shared by Mamoon's 6 screens.
// Header-only on purpose: no extra .cpp has to be added to the build list.
// UI ONLY: nothing in here touches a database.
#pragma once

#include <QColor>
#include <QDialog>
#include <QFileDialog>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPdfWriter>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTextDocument>
#include <QVBoxLayout>

namespace OpsUi {

// ---------- Button styles (applied per widget, so we never touch styles.qss) ----------
inline void styleButton(QPushButton *b, const QString &bg, const QString &hover,
                        const QString &fg = "white", const QString &border = "none")
{
    b->setCursor(Qt::PointingHandCursor);
    b->setStyleSheet(QString("QPushButton{background:%1;color:%3;border:%4;border-radius:4px;"
                             "padding:7px 16px;font-weight:bold;}"
                             "QPushButton:hover{background:%2;}"
                             "QPushButton:disabled{background:#CFD8DC;color:#78909C;}")
                         .arg(bg, hover, fg, border));
}
inline void stylePrimary(QPushButton *b)   { styleButton(b, "#1565C0", "#0D47A1"); }
inline void styleSuccess(QPushButton *b)   { styleButton(b, "#2E7D32", "#1B5E20"); }
inline void styleDanger(QPushButton *b)    { styleButton(b, "#C62828", "#8E0000"); }
inline void styleSecondary(QPushButton *b) { styleButton(b, "white", "#E3F2FD", "#1565C0", "1px solid #1565C0"); }

// ---------- Labels ----------
inline QLabel *makeTitle(const QString &text, QWidget *parent = nullptr)
{
    auto *l = new QLabel(text, parent);
    l->setStyleSheet("font-size:22px;font-weight:bold;color:#0D47A1;");
    return l;
}

// ---------- Tables ----------
inline void setupTable(QTableWidget *t, const QStringList &headers)
{
    t->setColumnCount(headers.size());
    t->setHorizontalHeaderLabels(headers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setAlternatingRowColors(true);
    t->verticalHeader()->setVisible(false);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->horizontalHeader()->setHighlightSections(false);
    t->setShowGrid(false);
    t->setStyleSheet("QTableWidget{background:white;alternate-background-color:#F5F9FF;"
                     "border:1px solid #CFD8DC;color:#263238;selection-background-color:#BBDEFB;"
                     "selection-color:#0D47A1;}"
                     "QHeaderView::section{background:#1565C0;color:white;padding:6px;border:none;"
                     "font-weight:bold;}");
}

inline int addRow(QTableWidget *t, const QStringList &cells)
{
    const int r = t->rowCount();
    t->insertRow(r);
    for (int c = 0; c < cells.size(); ++c)
        t->setItem(r, c, new QTableWidgetItem(cells[c]));
    return r;
}

// Colours a status cell (Paid=green, Unpaid=red, Partially Paid=amber ...)
inline void colorStatus(QTableWidgetItem *it)
{
    if (!it) return;
    const QString s = it->text();
    QColor c("#455A64");
    if (s == "Paid" || s == "Active" || s == "Completed" || s == "Free" || s == "Done")
        c = QColor("#2E7D32");
    else if (s == "Unpaid" || s == "Inactive" || s == "Cancelled" || s == "Critical" || s == "Occupied")
        c = QColor("#C62828");
    else if (s == "Partially Paid" || s == "Pending" || s == "In Progress" || s == "Reserved")
        c = QColor("#EF6C00");
    it->setForeground(c);
    QFont f = it->font();
    f.setBold(true);
    it->setFont(f);
}

// ---------- Money / numbers ----------
inline QString money(double v)
{
    return "Rs " + QLocale(QLocale::English).toString(v, 'f', 0);
}
inline double toNumber(QString s)
{
    s.remove(',').remove("Rs").remove(' ');
    return s.toDouble();
}

// ---------- Generic "preview + save as PDF" popup (receipts, reports) ----------
// Uses only QtGui (QPdfWriter), so no extra Qt module has to be added to CMake.
inline void showHtmlPreview(QWidget *parent, const QString &title, const QString &html,
                            const QString &defaultFileName)
{
    QDialog dlg(parent);
    dlg.setWindowTitle(title);
    dlg.resize(560, 640);

    auto *lay = new QVBoxLayout(&dlg);
    auto *view = new QTextBrowser(&dlg);
    view->setHtml(html);
    lay->addWidget(view);

    auto *row = new QHBoxLayout;
    row->addStretch();
    auto *save = new QPushButton("Print / Save as PDF", &dlg);
    auto *close = new QPushButton("Close", &dlg);
    stylePrimary(save);
    styleSecondary(close);
    row->addWidget(save);
    row->addWidget(close);
    lay->addLayout(row);

    QObject::connect(close, &QPushButton::clicked, &dlg, &QDialog::accept);
    QObject::connect(save, &QPushButton::clicked, &dlg, [&dlg, html, defaultFileName]() {
        const QString path = QFileDialog::getSaveFileName(&dlg, "Save as PDF", defaultFileName,
                                                          "PDF files (*.pdf)");
        if (path.isEmpty()) return;
        QPdfWriter writer(path);
        QTextDocument doc;
        doc.setHtml(html);
        doc.print(&writer);
        QMessageBox::information(&dlg, "Saved", "File saved:\n" + path);
    });
    dlg.exec();
}

} // namespace OpsUi
