#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// ============================================================
//  mainwindow.h
//  Declares the MainWindow class and every dialog window
//  used by the BMCC Roomie Finder Qt application.
//
//  Qt UI replaces main.cpp's console menu.
//  ALL backend logic (database, matcher, filter) is unchanged.
//
//  Window hierarchy:
//    MainWindow          <- the app shell, always visible
//      RegisterDialog    <- form to create a new profile
//      MatchesWindow     <- ranked match results
//        BreakdownDialog <- per-dimension score explanation
//      ProfileDialog     <- view / edit a student profile
//      FilterDialog      <- set search filters
//      LogWindow         <- contact log history table
// ============================================================

#include "student.h"

#include "matcher.h"

#include "filter.h"

#include <QMainWindow>
#include <QDialog>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QListWidget>
#include <QListWidgetItem>
#include <QTableWidget>
#include <QGroupBox>
#include <QScrollArea>
#include <QFrame>
#include <QProgressBar>
#include <QMessageBox>
#include <QStatusBar>
#include <QString>
#include <QVector>
#include <sqlite3.h>
#include <vector>


// ============================================================
//  Shared stylesheet
//  Defined once here, applied everywhere via setStyleSheet().
//  Uses BMCC blue (#1A3A6B) as the primary brand color.
// ============================================================
inline QString appStyle() {
    return R"(
        QWidget {
            font-family: Segoe UI, Arial, sans-serif;
            font-size: 13px;
            color: #1a1a1a;
            background-color: #f5f5f5;
        }
        QMainWindow, QDialog {
            background-color: #f5f5f5;
        }
        QPushButton {
            background-color: #1A3A6B;
            color: white;
            border: none;
            border-radius: 6px;
            padding: 8px 16px;
            font-size: 13px;
            font-weight: 500;
            min-height: 32px;
        }
        QPushButton:hover    { background-color: #224d8f; }
        QPushButton:pressed  { background-color: #122a50; }
        QPushButton#secondary {
            background-color: white;
            color: #1A3A6B;
            border: 1px solid #1A3A6B;
        }
        QPushButton#secondary:hover { background-color: #e8f0fb; }
        QPushButton#danger {
            background-color: #c0392b;
        }
        QPushButton#danger:hover { background-color: #e74c3c; }
        QLineEdit, QSpinBox, QComboBox {
            border: 1px solid #cccccc;
            border-radius: 5px;
            padding: 6px 10px;
            background-color: white;
            min-height: 30px;
        }
        QLineEdit:focus, QSpinBox:focus, QComboBox:focus {
            border-color: #1A3A6B;
        }
        QGroupBox {
            border: 1px solid #ddd;
            border-radius: 8px;
            margin-top: 10px;
            padding: 12px;
            background-color: white;
            font-weight: 500;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            top: -7px;
            padding: 0 4px;
            color: #1A3A6B;
            font-size: 12px;
        }
        QListWidget {
            border: 1px solid #ddd;
            border-radius: 6px;
            background-color: white;
            outline: none;
        }
        QListWidget::item { border-bottom: 1px solid #f0f0f0; padding: 4px; }
        QListWidget::item:selected {
            background-color: #e8f0fb;
            color: #1a1a1a;
        }
        QTableWidget {
            border: 1px solid #ddd;
            border-radius: 6px;
            background-color: white;
            gridline-color: #f0f0f0;
        }
        QHeaderView::section {
            background-color: #1A3A6B;
            color: white;
            padding: 8px;
            border: none;
            font-weight: 500;
        }
        QProgressBar {
            border: none;
            border-radius: 3px;
            background-color: #e8e8e8;
            height: 8px;
            text-align: center;
        }
        QProgressBar::chunk { border-radius: 3px; background-color: #1A3A6B; }
        QLabel#heading {
            font-size: 18px;
            font-weight: 600;
            color: #1A3A6B;
        }
        QLabel#subheading {
            font-size: 13px;
            color: #666666;
        }
        QStatusBar { background-color: #1A3A6B; color: white; }

    )";
}


// ============================================================
//  RegisterDialog
//  A form with fields for every Student property.
//  Calls dbInsert() on Save.
// ============================================================
class RegisterDialog : public QDialog {
    Q_OBJECT
public:
    explicit RegisterDialog(sqlite3* db,
                            std::vector<Student>& students,
                            QWidget* parent = nullptr);
private slots:
    void onSave();
private:
    sqlite3*              m_db;
    std::vector<Student>& m_students;

    QLineEdit* m_name;
    QLineEdit* m_id;
    QLineEdit* m_email;
    QSpinBox*  m_budgetMin;
    QSpinBox*  m_budgetMax;
    QComboBox* m_studyHabit;
    QSpinBox*  m_maxCommute;
    QComboBox* m_sleepSchedule;
    QSpinBox*  m_cleanliness;
    QCheckBox* m_hasChildren;
    QCheckBox* m_hasPets;
};


// ============================================================
//  BreakdownDialog
//  Shows the per-dimension score explanation for one match.
// ============================================================
class BreakdownDialog : public QDialog {
    Q_OBJECT
public:
    explicit BreakdownDialog(const Student& searcher,
                             const Student& candidate,
                             QWidget* parent = nullptr);
private:
    void addRow(QGridLayout* layout, int row,
                const QString& label, int pts, int maxPts,
                const QString& reason, const QString& color);
};


// ============================================================
//  MatchesWindow
//  Displays ranked match results in a scrollable card list.
//  Each card has a score bar and a Details button.
// ============================================================
class MatchesWindow : public QWidget {
    Q_OBJECT
public:
    explicit MatchesWindow(sqlite3* db,
                           const Student& searcher,
                           const std::vector<Student>& pool,
                           QWidget* parent = nullptr);
private:
    sqlite3*       m_db;
    Student        m_searcher;
    std::vector<MatchResult> m_matches;

    void buildCard(QVBoxLayout* layout, const MatchResult& m, int rank);
};


// ============================================================
//  ProfileDialog
//  View or edit an existing student profile.
// ============================================================
class ProfileDialog : public QDialog {
    Q_OBJECT
public:
    explicit ProfileDialog(sqlite3* db,
                           std::vector<Student>& students,
                           const Student& s,
                           QWidget* parent = nullptr);
private slots:
    void onEdit();
    void onSaveEdit();
private:
    sqlite3*              m_db;
    std::vector<Student>& m_students;
    Student               m_student;
    bool                  m_editing = false;

    // View labels
    QLabel* m_valBudget;
    QLabel* m_valCommute;
    QLabel* m_valStudy;
    QLabel* m_valSleep;
    QLabel* m_valClean;
    QLabel* m_valChildren;
    QLabel* m_valPets;

    // Edit fields (hidden until edit mode)
    QSpinBox*  m_eBudgetMin;
    QSpinBox*  m_eBudgetMax;
    QSpinBox*  m_eCommute;
    QComboBox* m_eStudy;
    QComboBox* m_eSleep;
    QSpinBox*  m_eClean;
    QCheckBox* m_eChildren;
    QCheckBox* m_ePets;

    QPushButton* m_editBtn;
    QPushButton* m_saveBtn;

    void setViewMode();
    void setEditMode();
};


// ============================================================
//  FilterDialog
//  Lets the user set filter constraints before matching.
// ============================================================
class FilterDialog : public QDialog {
    Q_OBJECT
public:
    explicit FilterDialog(Filter& activeFilter,
                          QWidget* parent = nullptr);
    Filter getFilter() const { return m_filter; }
private slots:
    void onApply();
    void onClear();
private:
    Filter&   m_filter;
    QSpinBox* m_maxBudget;
    QSpinBox* m_minBudget;
    QSpinBox* m_maxCommute;
    QCheckBox* m_familyOnly;
    QCheckBox* m_noPets;
    QCheckBox* m_quietOnly;
};


// ============================================================
//  LogWindow
//  Shows the contact_log table in a QTableWidget.
// ============================================================
class LogWindow : public QWidget {
    Q_OBJECT
public:
    explicit LogWindow(sqlite3* db, QWidget* parent = nullptr);
private:
    sqlite3* m_db;
    QTableWidget* m_table;
    void loadLog();
};


// ============================================================
//  MainWindow
//  The application shell.  Contains the nav sidebar and
//  a central area that hosts all other windows/dialogs.
// ============================================================
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private slots:
    void onRegister();
    void onFindMatches();
    void onViewProfile();
    void onFilters();
    void onContactLog();
    void onRefresh();

private:
    sqlite3*             m_db  = nullptr;
    std::vector<Student> m_students;
    Filter               m_activeFilter;

    // Stat labels in the sidebar
    QLabel* m_lblStudentCount;
    QLabel* m_lblFilterStatus;

    // Central welcome area
    QWidget*     m_central;
    QVBoxLayout* m_centralLayout;

    void updateStats();
    void buildSidebar(QWidget* sidebar);
    void buildWelcomePanel();

    // Helper: pick a student by showing a list dialog
    // Returns index in m_students, or -1 if cancelled
    int pickStudent(const QString& title, const QString& prompt);
};


#endif // MAINWINDOW_H
