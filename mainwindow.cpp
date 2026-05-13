// ============================================================
//  mainwindow.cpp
//  Implements every class declared in mainwindow.h.
//
//  The backend (database, matcher, filter) is called exactly
//  as it was in the console version.  Qt only provides the
//  visual layer — buttons, forms, labels, tables.
// ============================================================

#include "mainwindow.h"
#include "database.h"
#include "matcher.h"
#include "filter.h"
#include "student.h"

#include <QApplication>
#include <QSplitter>
#include <QScrollArea>
#include <QFrame>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QFont>
#include <QSizePolicy>
#include <QSpacerItem>
#include <algorithm>

using namespace std;


// ============================================================
//  Helper: create a horizontal separator line
// ============================================================
static QFrame* makeLine() {
    QFrame* f = new QFrame();
    f->setFrameShape(QFrame::HLine);
    f->setStyleSheet("color: #e0e0e0;");
    return f;
}

// Helper: bold label
static QLabel* boldLabel(const QString& text) {
    QLabel* l = new QLabel(text);
    QFont f = l->font();
    f.setBold(true);
    l->setFont(f);
    return l;
}

// Helper: section header label
static QLabel* sectionLabel(const QString& text) {
    QLabel* l = new QLabel(text.toUpper());
    l->setStyleSheet("color: #1A3A6B; font-size: 11px; font-weight: 600;"
                     "letter-spacing: 1px; padding: 4px 0;");
    return l;
}

// Helper: convert std::string to QString
static QString qs(const std::string& s) { return QString::fromStdString(s); }
static std::string ss(const QString& q) { return q.toStdString(); }


// ============================================================
//  RegisterDialog
// ============================================================

RegisterDialog::RegisterDialog(sqlite3* db,
                               vector<Student>& students,
                               QWidget* parent)
    : QDialog(parent), m_db(db), m_students(students)
{
    setWindowTitle("Register New Student");
    setMinimumWidth(440);
    setStyleSheet(appStyle());

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setSpacing(12);
    root->setContentsMargins(20, 20, 20, 20);

    // Title
    QLabel* title = new QLabel("New Student Profile");
    title->setObjectName("heading");
    root->addWidget(title);
    root->addWidget(makeLine());

    // Identity group
    QGroupBox* idGroup = new QGroupBox("Identity");
    QFormLayout* idForm = new QFormLayout(idGroup);
    idForm->setSpacing(8);

    m_name  = new QLineEdit(); m_name->setPlaceholderText("Full name");
    m_id    = new QLineEdit(); m_id->setPlaceholderText("e.g. 12345678");
    m_email = new QLineEdit(); m_email->setPlaceholderText("student@bmcc.cuny.edu");

    idForm->addRow("Full name:",   m_name);
    idForm->addRow("Student ID:",  m_id);
    idForm->addRow("Email:",       m_email);
    root->addWidget(idGroup);

    // Budget group
    QGroupBox* budGroup = new QGroupBox("Housing Budget ($/month)");
    QHBoxLayout* budLayout = new QHBoxLayout(budGroup);

    m_budgetMin = new QSpinBox();
    m_budgetMin->setRange(0, 9999);
    m_budgetMin->setPrefix("$");
    m_budgetMin->setValue(800);

    m_budgetMax = new QSpinBox();
    m_budgetMax->setRange(0, 9999);
    m_budgetMax->setPrefix("$");
    m_budgetMax->setValue(1200);

    budLayout->addWidget(new QLabel("Min:"));
    budLayout->addWidget(m_budgetMin);
    budLayout->addSpacing(16);
    budLayout->addWidget(new QLabel("Max:"));
    budLayout->addWidget(m_budgetMax);
    budLayout->addStretch();
    root->addWidget(budGroup);

    // Preferences group
    QGroupBox* prefGroup = new QGroupBox("Lifestyle Preferences");
    QFormLayout* prefForm = new QFormLayout(prefGroup);
    prefForm->setSpacing(8);

    m_studyHabit = new QComboBox();
    m_studyHabit->addItem("Quiet hours needed",  1);
    m_studyHabit->addItem("Group study is fine", 2);
    m_studyHabit->addItem("Flexible",            3);

    m_maxCommute = new QSpinBox();
    m_maxCommute->setRange(1, 120);
    m_maxCommute->setSuffix(" min");
    m_maxCommute->setValue(30);

    m_sleepSchedule = new QComboBox();
    m_sleepSchedule->addItem("Early bird (up before 7am)", 1);
    m_sleepSchedule->addItem("Night owl (after midnight)", 2);
    m_sleepSchedule->addItem("Flexible",                   3);

    m_cleanliness = new QSpinBox();
    m_cleanliness->setRange(1, 5);
    m_cleanliness->setValue(3);
    m_cleanliness->setToolTip("1 = very relaxed, 5 = very tidy");

    prefForm->addRow("Study habit:",    m_studyHabit);
    prefForm->addRow("Max commute:",    m_maxCommute);
    prefForm->addRow("Sleep schedule:", m_sleepSchedule);
    prefForm->addRow("Cleanliness:",    m_cleanliness);
    root->addWidget(prefGroup);

    // Household group
    QGroupBox* hhGroup = new QGroupBox("Household");
    QHBoxLayout* hhLayout = new QHBoxLayout(hhGroup);
    m_hasChildren = new QCheckBox("I have children");
    m_hasPets     = new QCheckBox("I have pets");
    hhLayout->addWidget(m_hasChildren);
    hhLayout->addWidget(m_hasPets);
    hhLayout->addStretch();
    root->addWidget(hhGroup);

    // Buttons
    root->addWidget(makeLine());
    QHBoxLayout* btnRow = new QHBoxLayout();
    QPushButton* cancelBtn = new QPushButton("Cancel");
    cancelBtn->setObjectName("secondary");
    QPushButton* saveBtn = new QPushButton("Save Profile");

    btnRow->addWidget(cancelBtn);
    btnRow->addStretch();
    btnRow->addWidget(saveBtn);
    root->addLayout(btnRow);

    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveBtn,   &QPushButton::clicked, this, &RegisterDialog::onSave);
}

void RegisterDialog::onSave() {
    // ── Validation ───────────────────────────────────────────
    if (m_name->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Missing field", "Please enter a name.");
        return;
    }
    QString id = m_id->text().trimmed();
    if (id.length() != 8) {
        QMessageBox::warning(this, "Invalid ID",
                             "Student ID must be exactly 8 digits (e.g. 12345678).");
        return;
    }
    for (QChar c : id) {
        if (!c.isDigit()) {
            QMessageBox::warning(this, "Invalid ID",
                                 "Student ID must contain digits only (e.g. 12345678).");
            return;
        }
    }
    if (!m_email->text().contains('@')) {
        QMessageBox::warning(this, "Invalid email",
                             "Please enter a valid email address.");
        return;
    }
    if (m_budgetMin->value() > m_budgetMax->value()) {
        QMessageBox::warning(this, "Budget error",
                             "Minimum budget cannot exceed maximum budget.");
        return;
    }

    // ── Build Student struct ─────────────────────────────────
    Student s;
    s.name          = ss(m_name->text().trimmed());
    s.studentID     = ss(id);
    s.contactEmail  = ss(m_email->text().trimmed());
    s.budgetMin     = m_budgetMin->value();
    s.budgetMax     = m_budgetMax->value();
    s.studyHabit    = m_studyHabit->currentData().toInt();
    s.maxCommute    = m_maxCommute->value();
    s.sleepSchedule = m_sleepSchedule->currentData().toInt();
    s.cleanliness   = m_cleanliness->value();
    s.hasChildren   = m_hasChildren->isChecked();
    s.hasPets       = m_hasPets->isChecked();

    // ── Insert into database ─────────────────────────────────
    if (!dbInsert(m_db, s)) {
        QMessageBox::warning(this, "Duplicate ID",
                             "A profile with ID " + qs(s.studentID) + " already exists.");
        return;
    }

    dbLoadAll(m_db, m_students);

    QMessageBox::information(this, "Success",
                             "Profile saved for " + qs(s.name) + "!");
    accept();
}


// ============================================================
//  BreakdownDialog
// ============================================================

BreakdownDialog::BreakdownDialog(const Student& a,
                                 const Student& b,
                                 QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Score Breakdown — " + qs(b.name));
    setMinimumWidth(500);
    setStyleSheet(appStyle());

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setSpacing(12);
    root->setContentsMargins(20, 20, 20, 20);

    // Header
    int total = matchScore(a, b);
    QLabel* title = new QLabel("Score Breakdown: " + qs(b.name));
    title->setObjectName("heading");
    root->addWidget(title);

    QLabel* totalLbl = new QLabel(
        QString("Total score: <b>%1 / 100</b>").arg(total));
    totalLbl->setStyleSheet("font-size: 15px; color: #1A3A6B;");
    root->addWidget(totalLbl);
    root->addWidget(makeLine());

    // Grid of dimension rows
    QGroupBox* box = new QGroupBox("Dimension breakdown");
    QGridLayout* grid = new QGridLayout(box);
    grid->setSpacing(8);
    grid->setColumnStretch(0, 2);
    grid->setColumnStretch(1, 3);
    grid->setColumnStretch(2, 1);

    // Header row
    grid->addWidget(boldLabel("Dimension"), 0, 0);
    grid->addWidget(boldLabel("Score"),     0, 1);
    grid->addWidget(boldLabel("Reason"),    0, 2);

    // ── Budget ───────────────────────────────────────────────
    {
        int pts = 0; QString reason;
        bool ov = (a.budgetMax >= b.budgetMin) && (b.budgetMax >= a.budgetMin);
        if (ov) { pts = 30; reason = "Ranges overlap"; }
        else {
            int g = max(a.budgetMin-b.budgetMax, b.budgetMin-a.budgetMax);
            if      (g<=200){pts=15;reason=QString("Gap $%1 (close)").arg(g);}
            else if (g<=400){pts=5; reason=QString("Gap $%1 (far)").arg(g);}
            else            {pts=0; reason=QString("Gap $%1 (too far)").arg(g);}
        }
        addRow(grid, 1, "Budget overlap", pts, 30, reason,
               pts==30?"#1D9E75": pts>0?"#BA7517":"#c0392b");
    }
    // ── Study ────────────────────────────────────────────────
    {
        const char* lbl[]={"","Quiet","Group ok","Flexible"};
        int pts=0; QString reason;
        if(a.studyHabit==b.studyHabit){pts=20;reason=QString("Both: %1").arg(lbl[a.studyHabit]);}
        else if(a.studyHabit==3||b.studyHabit==3){pts=10;reason="One flexible";}
        else{pts=0;reason=QString("%1 vs %2 conflict").arg(lbl[a.studyHabit]).arg(lbl[b.studyHabit]);}
        addRow(grid,2,"Study habits",pts,20,reason,pts==20?"#1D9E75":pts>0?"#BA7517":"#c0392b");
    }
    // ── Commute ──────────────────────────────────────────────
    {
        int mc=max(a.maxCommute,b.maxCommute),pts=0; QString reason;
        if(mc<=20){pts=15;reason="Both within 20 min";}
        else if(mc<=35){pts=8;reason=QString("Max %1 min").arg(mc);}
        else{pts=0;reason=QString("Max %1 min (far)").arg(mc);}
        addRow(grid,3,"Commute zone",pts,15,reason,pts==15?"#1D9E75":pts>0?"#BA7517":"#c0392b");
    }
    // ── Sleep ────────────────────────────────────────────────
    {
        const char* lbl[]={"","Early bird","Night owl","Flexible"};
        int pts=0; QString reason;
        if(a.sleepSchedule==b.sleepSchedule){pts=15;reason=QString("Both: %1").arg(lbl[a.sleepSchedule]);}
        else if(a.sleepSchedule==3||b.sleepSchedule==3){pts=8;reason="One flexible";}
        else{pts=0;reason="Early vs Night conflict";}
        addRow(grid,4,"Sleep schedule",pts,15,reason,pts==15?"#1D9E75":pts>0?"#BA7517":"#c0392b");
    }
    // ── Cleanliness ──────────────────────────────────────────
    {
        int d=abs(a.cleanliness-b.cleanliness),pts=max(0,10-d*2);
        QString reason=QString("Level %1 vs %2 (diff=%3)").arg(a.cleanliness).arg(b.cleanliness).arg(d);
        addRow(grid,5,"Cleanliness",pts,10,reason,pts>=8?"#1D9E75":pts>0?"#BA7517":"#c0392b");
    }
    // ── Family ───────────────────────────────────────────────
    {
        int pts=0; QString reason;
        if(a.hasChildren==b.hasChildren){pts=10;reason=a.hasChildren?"Both have children":"Neither has children";}
        else if(a.hasPets||b.hasPets){pts=5;reason="Different + pets";}
        else{pts=3;reason="Different family status";}
        addRow(grid,6,"Family status",pts,10,reason,pts==10?"#1D9E75":pts>0?"#BA7517":"#c0392b");
    }

    root->addWidget(box);

    QPushButton* closeBtn = new QPushButton("Close");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    root->addWidget(closeBtn);
}

void BreakdownDialog::addRow(QGridLayout* grid, int row,
                             const QString& label, int pts, int maxPts,
                             const QString& reason, const QString& color) {
    grid->addWidget(new QLabel(label), row, 0);

    QWidget* barW = new QWidget();
    QHBoxLayout* barL = new QHBoxLayout(barW);
    barL->setContentsMargins(0,0,0,0); barL->setSpacing(6);

    QProgressBar* bar = new QProgressBar();
    bar->setRange(0, maxPts);
    bar->setValue(pts);
    bar->setTextVisible(false);
    bar->setFixedHeight(10);
    bar->setStyleSheet(QString("QProgressBar::chunk { background-color: %1; }").arg(color));
    barL->addWidget(bar);

    QLabel* ptLbl = new QLabel(QString("%1/%2").arg(pts).arg(maxPts));
    ptLbl->setStyleSheet(QString("font-weight:600; color:%1; min-width:40px;").arg(color));
    barL->addWidget(ptLbl);

    grid->addWidget(barW,     row, 1);
    grid->addWidget(new QLabel(reason), row, 2);
}


// ============================================================
//  MatchesWindow
// ============================================================

MatchesWindow::MatchesWindow(sqlite3* db,
                             const Student& searcher,
                             const vector<Student>& pool,
                             QWidget* parent)
    : QWidget(parent), m_db(db), m_searcher(searcher)
{
    setWindowTitle("Matches for " + qs(searcher.name));
    setMinimumWidth(520);
    setMinimumHeight(500);
    setStyleSheet(appStyle());

    m_matches = findTopMatches(pool, searcher);

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setSpacing(8);
    root->setContentsMargins(16, 16, 16, 16);

    QLabel* title = new QLabel("Top matches for " + qs(searcher.name));
    title->setObjectName("heading");
    root->addWidget(title);

    if (m_matches.empty()) {
        root->addWidget(new QLabel(
            "No matches found. Register more students or clear your filters."));
        return;
    }

    QLabel* sub = new QLabel(
        QString("%1 match(es) found").arg(m_matches.size()));
    sub->setObjectName("subheading");
    root->addWidget(sub);
    root->addWidget(makeLine());

    // Scrollable area for match cards
    QScrollArea* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    QWidget* inner = new QWidget();
    QVBoxLayout* innerLayout = new QVBoxLayout(inner);
    innerLayout->setSpacing(10);
    innerLayout->setContentsMargins(4, 4, 4, 4);

    for (int i = 0; i < (int)m_matches.size(); ++i) {
        buildCard(innerLayout, m_matches[i], i + 1);
    }
    innerLayout->addStretch();

    scroll->setWidget(inner);
    root->addWidget(scroll);
    QPushButton* closeBtn = new QPushButton("Close");
    closeBtn->setStyleSheet("background-color: #1A3A6B; color: white;"
                            "padding: 8px 20px; border-radius: 6px;");
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::close);
    root->addWidget(closeBtn);
}

void MatchesWindow::buildCard(QVBoxLayout* layout,
                              const MatchResult& m, int rank) {
    QFrame* card = new QFrame();
    card->setStyleSheet(rank == 1
                            ? "QFrame { background:white; border:2px solid #1A3A6B;"
                              "border-radius:10px; padding:4px; }"
                            : "QFrame { background:white; border:1px solid #ddd;"
                              "border-radius:10px; padding:4px; }");

    QVBoxLayout* cl = new QVBoxLayout(card);
    cl->setSpacing(8);

    // Header row: rank + name + score
    QHBoxLayout* hdr = new QHBoxLayout();
    QLabel* rankLbl = new QLabel(QString("#%1").arg(rank));
    rankLbl->setStyleSheet("font-size:18px; font-weight:600; color:#1A3A6B; min-width:30px;");

    QVBoxLayout* nameCol = new QVBoxLayout();
    QLabel* nameLbl = new QLabel(qs(m.candidate.name));
    nameLbl->setStyleSheet("font-size:15px; font-weight:600;");
    QLabel* idLbl = new QLabel(qs(m.candidate.studentID)
                               + "  ·  " + QString::number(m.candidate.maxCommute) + " min commute");
    idLbl->setStyleSheet("color:#888; font-size:12px;");
    nameCol->addWidget(nameLbl);
    nameCol->addWidget(idLbl);

    QLabel* scoreLbl = new QLabel(QString("%1").arg(m.score));
    scoreLbl->setStyleSheet(
        "font-size:24px; font-weight:700;"
        + QString("color:%1;").arg(m.score>=80?"#1D9E75":m.score>=60?"#BA7517":"#c0392b"));

    QLabel* scoreMax = new QLabel("/100");
    scoreMax->setStyleSheet("color:#aaa; font-size:12px;");

    QVBoxLayout* scoreCol = new QVBoxLayout();
    scoreCol->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    scoreCol->addWidget(scoreLbl);
    scoreCol->addWidget(scoreMax);

    hdr->addWidget(rankLbl);
    hdr->addLayout(nameCol, 1);
    hdr->addLayout(scoreCol);
    cl->addLayout(hdr);

    // Score bar
    QProgressBar* bar = new QProgressBar();
    bar->setRange(0, 100);
    bar->setValue(m.score);
    bar->setTextVisible(false);
    bar->setFixedHeight(8);
    bar->setStyleSheet(QString(
                           "QProgressBar { background:#eee; border-radius:4px; }"
                           "QProgressBar::chunk { background:%1; border-radius:4px; }"
                           ).arg(m.score>=80?"#1D9E75":m.score>=60?"#1A3A6B":"#BA7517"));
    cl->addWidget(bar);

    // Tag row
    QHBoxLayout* tags = new QHBoxLayout();
    tags->setSpacing(6);

    auto makeTag = [](const QString& text, const QString& bg,
                      const QString& col) -> QLabel* {
        QLabel* t = new QLabel(text);
        t->setStyleSheet(QString(
                             "background:%1; color:%2; border-radius:10px;"
                             "padding:3px 10px; font-size:11px; font-weight:500;"
                             ).arg(bg).arg(col));
        return t;
    };

    bool budgetOk = (m_searcher.budgetMax >= m.candidate.budgetMin) &&
                    (m.candidate.budgetMax >= m_searcher.budgetMin);
    tags->addWidget(makeTag(
        budgetOk ? "budget match" : "budget gap",
        budgetOk ? "#EAF3DE" : "#FAEEDA",
        budgetOk ? "#27500A" : "#633806"));

    bool studyMatch = (m_searcher.studyHabit == m.candidate.studyHabit);
    bool studyFlex  = (m_searcher.studyHabit == 3 ||
                      m.candidate.studyHabit == 3);
    tags->addWidget(makeTag(
        studyMatch ? "study match" : studyFlex ? "study flexible" : "study conflict",
        studyMatch ? "#EAF3DE" : studyFlex ? "#FAEEDA" : "#FCEBEB",
        studyMatch ? "#27500A" : studyFlex ? "#633806" : "#791F1F"));

    if (m.candidate.hasChildren)
        tags->addWidget(makeTag("has children", "#E6F1FB", "#0C447C"));
    if (m.candidate.hasPets)
        tags->addWidget(makeTag("has pets", "#FAEEDA", "#633806"));

    tags->addStretch();
    cl->addLayout(tags);

    // Buttons
    QHBoxLayout* btns = new QHBoxLayout();
    QPushButton* detailBtn  = new QPushButton("Score breakdown");
    QPushButton* contactBtn = new QPushButton("View contact");
    detailBtn->setObjectName("secondary");

    // Capture by value for lambdas
    Student candidate = m.candidate;
    Student searcher  = m_searcher;
    sqlite3* db       = m_db;

    connect(detailBtn, &QPushButton::clicked, this, [=]() {
        BreakdownDialog dlg(searcher, candidate, this);
        dlg.exec();
    });

    connect(contactBtn, &QPushButton::clicked, this, [=]() {
        dbLogContact(db, searcher.studentID, candidate.studentID);
        QMessageBox::information(this,
                                 "Contact info — " + qs(candidate.name),
                                 "Name:       " + qs(candidate.name) + "\n"
                                                                       "Student ID: " + qs(candidate.studentID) + "\n"
                                                                 "Email:      " + qs(candidate.contactEmail));
    });

    btns->addWidget(detailBtn);
    btns->addWidget(contactBtn);
    btns->addStretch();
    cl->addLayout(btns);

    layout->addWidget(card);
}


// ============================================================
//  ProfileDialog
// ============================================================

ProfileDialog::ProfileDialog(sqlite3* db,
                             vector<Student>& students,
                             const Student& s,
                             QWidget* parent)
    : QDialog(parent), m_db(db), m_students(students), m_student(s)
{
    setWindowTitle("Profile: " + qs(s.name));
    setMinimumWidth(420);
    setStyleSheet(appStyle());

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setSpacing(10);
    root->setContentsMargins(20, 20, 20, 20);

    // Header
    QLabel* title = new QLabel(qs(s.name));
    title->setObjectName("heading");
    QLabel* idLbl = new QLabel(qs(s.studentID) + "  ·  " + qs(s.contactEmail));
    idLbl->setObjectName("subheading");
    root->addWidget(title);
    root->addWidget(idLbl);
    root->addWidget(makeLine());

    // Info group (view mode)
    QGroupBox* infoBox = new QGroupBox("Profile details");
    QFormLayout* form = new QFormLayout(infoBox);
    form->setSpacing(8);

    const char* studyStr[] = {"","Quiet hours","Group ok","Flexible"};
    const char* sleepStr[] = {"","Early bird","Night owl","Flexible"};

    m_valBudget   = new QLabel(QString("$%1 – $%2/month").arg(s.budgetMin).arg(s.budgetMax));
    m_valCommute  = new QLabel(QString("%1 minutes").arg(s.maxCommute));
    m_valStudy    = new QLabel(studyStr[s.studyHabit]);
    m_valSleep    = new QLabel(sleepStr[s.sleepSchedule]);
    m_valClean    = new QLabel(QString("%1 / 5").arg(s.cleanliness));
    m_valChildren = new QLabel(s.hasChildren ? "Yes" : "No");
    m_valPets     = new QLabel(s.hasPets ? "Yes" : "No");

    form->addRow("Budget:",         m_valBudget);
    form->addRow("Max commute:",    m_valCommute);
    form->addRow("Study habit:",    m_valStudy);
    form->addRow("Sleep schedule:", m_valSleep);
    form->addRow("Cleanliness:",    m_valClean);
    form->addRow("Has children:",   m_valChildren);
    form->addRow("Has pets:",       m_valPets);

    // Edit widgets (hidden initially)
    m_eBudgetMin = new QSpinBox(); m_eBudgetMin->setRange(0,9999); m_eBudgetMin->setPrefix("$"); m_eBudgetMin->setValue(s.budgetMin); m_eBudgetMin->hide();
    m_eBudgetMax = new QSpinBox(); m_eBudgetMax->setRange(0,9999); m_eBudgetMax->setPrefix("$"); m_eBudgetMax->setValue(s.budgetMax); m_eBudgetMax->hide();
    m_eCommute   = new QSpinBox(); m_eCommute->setRange(1,120); m_eCommute->setSuffix(" min"); m_eCommute->setValue(s.maxCommute); m_eCommute->hide();
    m_eStudy     = new QComboBox(); m_eStudy->addItem("Quiet hours",1); m_eStudy->addItem("Group ok",2); m_eStudy->addItem("Flexible",3); m_eStudy->setCurrentIndex(s.studyHabit-1); m_eStudy->hide();
    m_eSleep     = new QComboBox(); m_eSleep->addItem("Early bird",1); m_eSleep->addItem("Night owl",2); m_eSleep->addItem("Flexible",3); m_eSleep->setCurrentIndex(s.sleepSchedule-1); m_eSleep->hide();
    m_eClean     = new QSpinBox(); m_eClean->setRange(1,5); m_eClean->setValue(s.cleanliness); m_eClean->hide();
    m_eChildren  = new QCheckBox("Has children"); m_eChildren->setChecked(s.hasChildren); m_eChildren->hide();
    m_ePets      = new QCheckBox("Has pets"); m_ePets->setChecked(s.hasPets); m_ePets->hide();

    root->addWidget(infoBox);

    // Buttons
    QHBoxLayout* btnRow = new QHBoxLayout();
    m_editBtn = new QPushButton("Edit Profile");
    m_editBtn->setObjectName("secondary");
    m_saveBtn = new QPushButton("Save Changes");
    m_saveBtn->hide();
    QPushButton* closeBtn = new QPushButton("Close");

    btnRow->addWidget(m_editBtn);
    btnRow->addWidget(m_saveBtn);
    btnRow->addStretch();
    btnRow->addWidget(closeBtn);
    root->addLayout(btnRow);

    connect(m_editBtn, &QPushButton::clicked, this, &ProfileDialog::onEdit);
    connect(m_saveBtn, &QPushButton::clicked, this, &ProfileDialog::onSaveEdit);
    connect(closeBtn,  &QPushButton::clicked, this, &QDialog::accept);
}

void ProfileDialog::onEdit() {
    m_valBudget->hide();   m_eBudgetMin->show(); m_eBudgetMax->show();
    m_valCommute->hide();  m_eCommute->show();
    m_valStudy->hide();    m_eStudy->show();
    m_valSleep->hide();    m_eSleep->show();
    m_valClean->hide();    m_eClean->show();
    m_valChildren->hide(); m_eChildren->show();
    m_valPets->hide();     m_ePets->show();
    m_editBtn->hide();
    m_saveBtn->show();
}

void ProfileDialog::onSaveEdit() {
    m_student.budgetMin     = m_eBudgetMin->value();
    m_student.budgetMax     = m_eBudgetMax->value();
    m_student.maxCommute    = m_eCommute->value();
    m_student.studyHabit    = m_eStudy->currentData().toInt();
    m_student.sleepSchedule = m_eSleep->currentData().toInt();
    m_student.cleanliness   = m_eClean->value();
    m_student.hasChildren   = m_eChildren->isChecked();
    m_student.hasPets       = m_ePets->isChecked();

    if (dbUpdate(m_db, m_student)) {
        dbLoadAll(m_db, m_students);
        QMessageBox::information(this, "Saved", "Profile updated successfully.");
        accept();
    } else {
        QMessageBox::warning(this, "Error", "Could not save changes.");
    }
}


// ============================================================
//  FilterDialog
// ============================================================

FilterDialog::FilterDialog(Filter& activeFilter, QWidget* parent)
    : QDialog(parent), m_filter(activeFilter)
{
    setWindowTitle("Set Filters");
    setMinimumWidth(380);
    setStyleSheet(appStyle());

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setSpacing(12);
    root->setContentsMargins(20, 20, 20, 20);

    QLabel* title = new QLabel("Filter candidates before matching");
    title->setObjectName("heading");
    root->addWidget(title);
    root->addWidget(new QLabel("Set constraints below. Leave at 0 to skip."));
    root->addWidget(makeLine());

    QGroupBox* box = new QGroupBox("Filter options");
    QFormLayout* form = new QFormLayout(box);
    form->setSpacing(10);

    m_maxBudget  = new QSpinBox(); m_maxBudget->setRange(0,9999); m_maxBudget->setPrefix("$"); m_maxBudget->setSuffix("/mo"); m_maxBudget->setValue(activeFilter.maxBudget);
    m_minBudget  = new QSpinBox(); m_minBudget->setRange(0,9999); m_minBudget->setPrefix("$"); m_minBudget->setSuffix("/mo"); m_minBudget->setValue(activeFilter.minBudget);
    m_maxCommute = new QSpinBox(); m_maxCommute->setRange(0,120); m_maxCommute->setSuffix(" min"); m_maxCommute->setValue(activeFilter.maxCommute);
    m_familyOnly = new QCheckBox("Family-friendly only (has children)"); m_familyOnly->setChecked(activeFilter.familyFriendlyOnly);
    m_noPets     = new QCheckBox("No pets only"); m_noPets->setChecked(activeFilter.noPetsOnly);
    m_quietOnly  = new QCheckBox("Quiet study habit only"); m_quietOnly->setChecked(activeFilter.quietStudyOnly);

    form->addRow("Max budget (0=off):", m_maxBudget);
    form->addRow("Min budget (0=off):", m_minBudget);
    form->addRow("Max commute (0=off):", m_maxCommute);
    form->addRow("", m_familyOnly);
    form->addRow("", m_noPets);
    form->addRow("", m_quietOnly);
    root->addWidget(box);

    root->addWidget(makeLine());
    QHBoxLayout* btnRow = new QHBoxLayout();
    QPushButton* clearBtn = new QPushButton("Clear all");
    clearBtn->setObjectName("secondary");
    QPushButton* applyBtn = new QPushButton("Apply Filters");

    btnRow->addWidget(clearBtn);
    btnRow->addStretch();
    btnRow->addWidget(applyBtn);
    root->addLayout(btnRow);

    connect(clearBtn, &QPushButton::clicked, this, &FilterDialog::onClear);
    connect(applyBtn, &QPushButton::clicked, this, &FilterDialog::onApply);
}

void FilterDialog::onApply() {
    m_filter.maxBudget          = m_maxBudget->value();
    m_filter.minBudget          = m_minBudget->value();
    m_filter.maxCommute         = m_maxCommute->value();
    m_filter.familyFriendlyOnly = m_familyOnly->isChecked();
    m_filter.noPetsOnly         = m_noPets->isChecked();
    m_filter.quietStudyOnly     = m_quietOnly->isChecked();
    m_filter.hasActiveFilters   =
        m_filter.maxBudget > 0 || m_filter.minBudget > 0 ||
        m_filter.maxCommute > 0 || m_filter.familyFriendlyOnly ||
        m_filter.noPetsOnly || m_filter.quietStudyOnly;
    accept();
}

void FilterDialog::onClear() {
    m_filter = Filter();
    accept();
}


// ============================================================
//  LogWindow
// ============================================================

LogWindow::LogWindow(sqlite3* db, QWidget* parent)
    : QWidget(parent), m_db(db)
{
    setWindowTitle("Contact Log");
    setMinimumWidth(600);
    setMinimumHeight(400);
    setStyleSheet(appStyle());

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setSpacing(8);
    root->setContentsMargins(16, 16, 16, 16);

    QLabel* title = new QLabel("Contact Log");
    title->setObjectName("heading");
    root->addWidget(title);
    root->addWidget(new QLabel("Every time a student views contact info, it is recorded here."));
    root->addWidget(makeLine());

    m_table = new QTableWidget();
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({"Viewer", "Looked up", "Timestamp", "IDs"});
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setAlternatingRowColors(true);
    root->addWidget(m_table);

    QPushButton* refreshBtn = new QPushButton("Refresh");
    connect(refreshBtn, &QPushButton::clicked, this, &LogWindow::loadLog);
    root->addWidget(refreshBtn);

    QPushButton* closeBtn = new QPushButton("Close");
    closeBtn->setStyleSheet("background-color: #1A3A6B; color: white;"
                            "padding: 8px 20px; border-radius: 6px;");
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::close);
    root->addWidget(closeBtn);

    loadLog();
}

void LogWindow::loadLog() {
    vector<ContactEntry> entries;
    dbGetContactLog(m_db, entries, 100);

    m_table->setRowCount(0);
    for (const auto& e : entries) {
        int row = m_table->rowCount();
        m_table->insertRow(row);
        m_table->setItem(row, 0, new QTableWidgetItem(qs(e.viewerName)));
        m_table->setItem(row, 1, new QTableWidgetItem(qs(e.targetName)));
        m_table->setItem(row, 2, new QTableWidgetItem(qs(e.timestamp)));
        m_table->setItem(row, 3, new QTableWidgetItem(
                                     qs(e.viewerID) + " -> " + qs(e.targetID)));
    }

    if (entries.empty()) {
        m_table->setRowCount(1);
        m_table->setItem(0, 0, new QTableWidgetItem("No entries yet"));
        m_table->setSpan(0, 0, 1, 4);
    }
}


// ============================================================
//  MainWindow
// ============================================================

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("BMCC Roomie Finder");
    setMinimumSize(820, 560);
    setStyleSheet(appStyle());

    // Open database
    if (!dbOpen(m_db)) {
        QMessageBox::critical(this, "Database error",
                              "Could not open roomie.db. Exiting.");
        QApplication::quit();
        return;
    }
    dbLoadAll(m_db, m_students);

    // ── Layout: sidebar + central ────────────────────────────
    QWidget* root = new QWidget();
    QHBoxLayout* rootLayout = new QHBoxLayout(root);
    rootLayout->setSpacing(0);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    setCentralWidget(root);

    // Sidebar
    QWidget* sidebar = new QWidget();
    sidebar->setFixedWidth(220);
    sidebar->setStyleSheet("background-color: #1A3A6B;");
    buildSidebar(sidebar);
    rootLayout->addWidget(sidebar);

    // Central area
    m_central = new QWidget();
    m_central->setStyleSheet("background-color: #f5f5f5;");
    m_centralLayout = new QVBoxLayout(m_central);
    m_centralLayout->setContentsMargins(24, 24, 24, 24);
    buildWelcomePanel();
    rootLayout->addWidget(m_central, 1);

    // Status bar
    statusBar()->showMessage("  BMCC Roomie Finder  |  Database: roomie.db");
    statusBar()->setStyleSheet("background-color: #1A3A6B; color: white;");

    updateStats();
}

MainWindow::~MainWindow() {
    dbClose(m_db);
}

void MainWindow::buildSidebar(QWidget* sidebar) {
    QVBoxLayout* sl = new QVBoxLayout(sidebar);
    sl->setSpacing(0);
    sl->setContentsMargins(0, 0, 0, 0);

    // Logo area
    QWidget* logoArea = new QWidget();
    logoArea->setStyleSheet("background-color: #122a50; padding: 8px;");
    QVBoxLayout* logoLayout = new QVBoxLayout(logoArea);
    QLabel* logoTitle = new QLabel("BMCC\nRoomie Finder");
    logoTitle->setStyleSheet("color: white; font-size: 16px; font-weight: 600;"
                             "padding: 16px 12px 8px;");
    logoTitle->setAlignment(Qt::AlignCenter);
    QLabel* logoSub = new QLabel("v5.0  |  Qt Edition");
    logoSub->setStyleSheet("color: #7fb3e8; font-size: 11px; padding-bottom: 12px;");
    logoSub->setAlignment(Qt::AlignCenter);
    logoLayout->addWidget(logoTitle);
    logoLayout->addWidget(logoSub);
    sl->addWidget(logoArea);

    // Stats
    QWidget* statsArea = new QWidget();
    statsArea->setStyleSheet("background-color: #1e4480; padding: 12px 16px;");
    QVBoxLayout* statsLayout = new QVBoxLayout(statsArea);
    statsLayout->setSpacing(4);

    QLabel* statsLbl = new QLabel("DATABASE");
    statsLbl->setStyleSheet("color: #7fb3e8; font-size: 10px; letter-spacing: 1px;");

    m_lblStudentCount = new QLabel("0 students");
    m_lblStudentCount->setStyleSheet("color: white; font-size: 13px;");

    m_lblFilterStatus = new QLabel("No filters active");
    m_lblFilterStatus->setStyleSheet("color: #7fb3e8; font-size: 11px;");

    statsLayout->addWidget(statsLbl);
    statsLayout->addWidget(m_lblStudentCount);
    statsLayout->addWidget(m_lblFilterStatus);
    sl->addWidget(statsArea);

    // Nav buttons
    auto navBtn = [](const QString& text) -> QPushButton* {
        QPushButton* b = new QPushButton(text);
        b->setStyleSheet(
            "QPushButton { background:transparent; color:white; border:none;"
            "text-align:left; padding:12px 20px; font-size:13px; }"
            "QPushButton:hover { background-color: rgba(255,255,255,0.1); }"
            "QPushButton:pressed { background-color: rgba(255,255,255,0.2); }");
        return b;
    };

    QPushButton* btnRegister = navBtn("+ Register student");
    QPushButton* btnMatch    = navBtn("  Find matches");
    QPushButton* btnView     = navBtn("  View profile");
    QPushButton* btnFilter   = navBtn("  Set filters");
    QPushButton* btnLog      = navBtn("  Contact log");
    QPushButton* btnRefresh  = navBtn("  Refresh data");

    sl->addWidget(makeLine());
    sl->addWidget(btnRegister);
    sl->addWidget(btnMatch);
    sl->addWidget(btnView);
    sl->addWidget(btnFilter);
    sl->addWidget(btnLog);
    sl->addWidget(makeLine());
    sl->addWidget(btnRefresh);
    sl->addStretch();

    connect(btnRegister, &QPushButton::clicked, this, &MainWindow::onRegister);
    connect(btnMatch,    &QPushButton::clicked, this, &MainWindow::onFindMatches);
    connect(btnView,     &QPushButton::clicked, this, &MainWindow::onViewProfile);
    connect(btnFilter,   &QPushButton::clicked, this, &MainWindow::onFilters);
    connect(btnLog,      &QPushButton::clicked, this, &MainWindow::onContactLog);
    connect(btnRefresh,  &QPushButton::clicked, this, &MainWindow::onRefresh);
}

void MainWindow::buildWelcomePanel() {
    while (QLayoutItem* item = m_centralLayout->takeAt(0)) {
        delete item->widget();
        delete item;
    }

    QLabel* welcome = new QLabel("Welcome to BMCC Roomie Finder");
    welcome->setObjectName("heading");

    QLabel* sub = new QLabel(
        "Use the sidebar to register students, find matches, and manage profiles.");
    sub->setObjectName("subheading");
    sub->setWordWrap(true);

    m_centralLayout->addWidget(welcome);
    m_centralLayout->addWidget(sub);
    m_centralLayout->addWidget(makeLine());

    // Quick stats cards
    QHBoxLayout* statsRow = new QHBoxLayout();
    statsRow->setSpacing(12);

    auto statCard = [](const QString& val, const QString& lbl) -> QWidget* {
        QWidget* card = new QWidget();
        card->setStyleSheet("background:white; border-radius:8px; padding:16px;");
        QVBoxLayout* cl = new QVBoxLayout(card);
        QLabel* v = new QLabel(val); v->setStyleSheet("font-size:28px; font-weight:600; color:#1A3A6B;");
        QLabel* l = new QLabel(lbl); l->setStyleSheet("font-size:12px; color:#888;");
        cl->addWidget(v); cl->addWidget(l);
        return card;
    };

    vector<ContactEntry> logEntries;
    dbGetContactLog(m_db, logEntries, 9999);

    statsRow->addWidget(statCard(QString::number(m_students.size()), "Students registered"));
    statsRow->addWidget(statCard(QString::number(logEntries.size()), "Contact log entries"));
    statsRow->addStretch();
    m_centralLayout->addLayout(statsRow);
    m_centralLayout->addStretch();
}

void MainWindow::updateStats() {
    m_lblStudentCount->setText(
        QString::number(m_students.size()) + " student(s)");
    m_lblFilterStatus->setText(
        m_activeFilter.hasActiveFilters ? "Filters: ACTIVE" : "No filters active");
}

int MainWindow::pickStudent(const QString& title, const QString& prompt) {
    if (m_students.empty()) {
        QMessageBox::information(this, title, "No students registered yet.");
        return -1;
    }

    QDialog dlg(this);
    dlg.setWindowTitle(title);
    dlg.setStyleSheet(appStyle());
    dlg.setMinimumWidth(320);

    QVBoxLayout* l = new QVBoxLayout(&dlg);
    l->addWidget(new QLabel(prompt));

    QListWidget* list = new QListWidget();
    for (const auto& s : m_students) {
        list->addItem(qs(s.name) + "  [" + qs(s.studentID) + "]");
    }
    list->setCurrentRow(0);
    l->addWidget(list);

    QDialogButtonBox* bb = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    l->addWidget(bb);

    if (dlg.exec() != QDialog::Accepted) return -1;
    return list->currentRow();
}

void MainWindow::onRegister() {
    RegisterDialog dlg(m_db, m_students, this);
    dlg.exec();
    updateStats();
    buildWelcomePanel();
}

void MainWindow::onFindMatches() {
    int idx = pickStudent("Find matches", "Select the student who is searching:");
    if (idx == -1) return;

    vector<Student> pool;
    dbLoadFiltered(m_db, pool, m_activeFilter);

    // Remove the searcher from the pool
    pool.erase(
        remove_if(pool.begin(), pool.end(),
                  [&](const Student& s) {
                      return s.studentID == m_students[idx].studentID;
                  }),
        pool.end());

    if (pool.empty()) {
        QMessageBox::information(this, "No candidates",
                                 "No candidates found with the current filters.\n"
                                 "Try clearing your filters first.");
        return;
    }

    MatchesWindow* w = new MatchesWindow(m_db, m_students[idx], pool, this);
    w->setAttribute(Qt::WA_DeleteOnClose);
    w->show();
}

void MainWindow::onViewProfile() {
    int idx = pickStudent("View profile", "Select a student:");
    if (idx == -1) return;

    ProfileDialog dlg(m_db, m_students, m_students[idx], this);
    dlg.exec();
    dbLoadAll(m_db, m_students);
    updateStats();
}

void MainWindow::onFilters() {
    FilterDialog dlg(m_activeFilter, this);
    dlg.exec();
    updateStats();
    statusBar()->showMessage(
        m_activeFilter.hasActiveFilters
            ? "  Filters are ACTIVE — matches will be pre-filtered"
            : "  No filters active  |  Database: roomie.db");
}

void MainWindow::onContactLog() {
    LogWindow* w = new LogWindow(m_db, this);
    w->setAttribute(Qt::WA_DeleteOnClose);
    w->show();
}

void MainWindow::onRefresh() {
    dbLoadAll(m_db, m_students);
    buildWelcomePanel();
    updateStats();
    statusBar()->showMessage("  Data refreshed from database.");
}
