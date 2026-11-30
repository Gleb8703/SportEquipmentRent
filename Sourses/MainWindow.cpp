#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include <QFileDialog>
#include <QSplitter>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QRegularExpression>
#include <QDateTime>
#include <algorithm>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      fileManager("sportsEq_state.txt", "sportsEq_log.txt") {
    calendarStartDate = QDate::currentDate().addDays(-2);
    setupUI();
    applyStylesheet();
    loadPersistentState();
    refreshAllViews();
    updateSelectionActions();
}

void MainWindow::closeEvent(QCloseEvent *event) {
    flushNewLogsToFile();
    savePersistentState(false);
    fileManager.appendLog(QString("Приложение закрыто."));
    QMainWindow::closeEvent(event);
}

void MainWindow::loadPersistentState() {
    if (!fileManager.stateFileExists()) {
        populateInitialData();
        flushNewLogsToFile();
        fileManager.appendLog(QString("Первый запуск программы: создан стартовый каталог инвентаря."));
        savePersistentState(false);
        return;
    }

    try {
        PersistedState st = fileManager.loadState();
        manager.restoreState(st);
        fileManager.appendLog(QString("Состояние программы загружено при запуске."));
    } catch (const std::exception& e) {
        populateInitialData();
        flushNewLogsToFile();
        fileManager.appendLog(QString("Ошибка загрузки состояния, использован стартовый каталог: %1").arg(e.what()));
    }
}

void MainWindow::savePersistentState(bool showErrorPopup) {
    try {
        fileManager.saveState(manager.exportState());
    } catch (const std::exception& e) {
        fileManager.appendLog(QString("Ошибка сохранения состояния: %1").arg(e.what()));        if (showErrorPopup) {
            QMessageBox::critical(this, "Ошибка сохранения", e.what());
        }
    }
}

void MainWindow::flushNewLogsToFile() {
    const auto& records = manager.getLogger().getRecords();
    while (lastFlushedLogCount < records.size()) {
        const auto& entry = records[lastFlushedLogCount];
        fileManager.appendLog(entry.second);
        ++lastFlushedLogCount;
    }
}

void MainWindow::onCreateReport() {
    flushNewLogsToFile();
    QString defaultName = QString("sportsEq_report_%1.txt")
                              .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Сохранить текстовый отчёт",
        defaultName,
        "Текстовые файлы (*.txt);;Все файлы (*)"
    );
    if (fileName.isEmpty()) return;

    try {
        std::string savedPath = fileManager.generateTextReport(manager, fileName.toStdString());
        QMessageBox::information(
            this,
            "Отчёт создан",
            QString("Текстовый отчёт успешно сохранён:\n%1").arg(QString::fromStdString(savedPath))
        );
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка создания отчёта", e.what());
    }
}

void MainWindow::setupUI() {
    setWindowTitle("Система управления пунктом проката спортивного инвентаря");
    resize(1400, 780);
    setMinimumSize(1120, 640);

    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout* outerLayout = new QVBoxLayout(centralWidget);
    outerLayout->setContentsMargins(0, 0, 0, 0);
    outerLayout->setSpacing(0);

    // --- Верхняя полоса с кнопкой меню (☰) в левом верхнем углу ---
    QFrame* topHeaderBar = new QFrame();
    topHeaderBar->setObjectName("topHeaderBar");
    topHeaderBar->setFixedHeight(46);

    QHBoxLayout* headerLay = new QHBoxLayout(topHeaderBar);
    headerLay->setContentsMargins(10, 6, 14, 6);
    headerLay->setSpacing(10);

    menuToggleBtn = new QPushButton("☰");
    menuToggleBtn->setObjectName("burgerBtn");
    menuToggleBtn->setToolTip("Открыть или скрыть меню");
    menuToggleBtn->setFixedSize(34, 34);

    QLabel* appTitleLabel = new QLabel("ПРОКАТ ИНВЕНТАРЯ");
    appTitleLabel->setObjectName("appHeaderTitle");

    headerLay->addWidget(menuToggleBtn);
    headerLay->addWidget(appTitleLabel);
    headerLay->addStretch();

    outerLayout->addWidget(topHeaderBar);

    // --- Рабочая зона: боковое меню + страницы ---
    QHBoxLayout* rootLayout = new QHBoxLayout();
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    sideMenuFrame = new QFrame();
    sideMenuFrame->setObjectName("sideMenuFrame");
    sideMenuFrame->setFixedWidth(240);

    QVBoxLayout* sideLayout = new QVBoxLayout(sideMenuFrame);
    sideLayout->setContentsMargins(10, 12, 10, 14);
    sideLayout->setSpacing(10);

    navList = new QListWidget();
    navList->setObjectName("navList");
    navList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    navList->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    navList->setFrameShape(QFrame::NoFrame);
    navList->setFocusPolicy(Qt::NoFocus);
    navList->addItem("Прокат и каталог");
    navList->addItem("Редактирование и добавление");
    navList->addItem("Календарь аренды");
    navList->setCurrentRow(0);
    navList->setFixedHeight(148);
    sideLayout->addWidget(navList);

    sideLayout->addStretch();

    QPushButton* reportBtn = new QPushButton("Создать отчёт");
    reportBtn->setObjectName("primaryBtn");
    sideLayout->addWidget(reportBtn);

    rootLayout->addWidget(sideMenuFrame);

    pagesStack = new QStackedWidget();
    pagesStack->setContentsMargins(12, 12, 12, 12);

    QWidget* rentalPage = new QWidget();
    QWidget* editPage = new QWidget();
    QWidget* calendarPage = new QWidget();

    setupRentalPage(rentalPage);
    setupEditPage(editPage);
    setupCalendarPage(calendarPage);

    pagesStack->addWidget(rentalPage);
    pagesStack->addWidget(editPage);
    pagesStack->addWidget(calendarPage);

    rootLayout->addWidget(pagesStack, 1);
    outerLayout->addLayout(rootLayout, 1);

    connect(menuToggleBtn, &QPushButton::clicked, this, &MainWindow::onToggleMenu);
    connect(navList, &QListWidget::currentRowChanged, this, &MainWindow::onNavChanged);
    connect(reportBtn, &QPushButton::clicked, this, &MainWindow::onCreateReport);
}

void MainWindow::onToggleMenu() {
    sideMenuFrame->setVisible(!sideMenuFrame->isVisible());
}

void MainWindow::setupRentalPage(QWidget* page) {
    QVBoxLayout* mainLayout = new QVBoxLayout(page);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(12);

    QFrame* topPanel = new QFrame();
    topPanel->setObjectName("topPanel");
    QHBoxLayout* topBar = new QHBoxLayout(topPanel);
    topBar->setContentsMargins(12, 10, 12, 10);
    topBar->setSpacing(8);

    searchEdit = new QLineEdit();
    searchEdit->setPlaceholderText("Поиск по производителю, названию или арендатору...");
    searchEdit->setClearButtonEnabled(true);

    filterStatusCombo = new QComboBox();
    filterStatusCombo->addItems({"Все статусы", "Только свободные", "В прокате"});

    filterCategoryCombo = new QComboBox();
    filterCategoryCombo->addItems({"Все категории", "Зимний инвентарь", "Велоспорт", "Водный инвентарь"});

    QPushButton* resetFilterBtn = new QPushButton("Сбросить");
    resetFilterBtn->setObjectName("secondaryBtn");

    sortPriceBtn = new QPushButton("Цена ↑");
    sortPriceBtn->setObjectName("secondaryBtn");

    QPushButton* historyBtn = new QPushButton("История клиента");
    historyBtn->setObjectName("secondaryBtn");

    topBar->addWidget(new QLabel("Поиск:"));
    topBar->addWidget(searchEdit, 2);
    topBar->addWidget(new QLabel("Статус:"));
    topBar->addWidget(filterStatusCombo, 1);
    topBar->addWidget(new QLabel("Категория:"));
    topBar->addWidget(filterCategoryCombo, 1);
    topBar->addWidget(resetFilterBtn);
    topBar->addWidget(sortPriceBtn);
    topBar->addWidget(historyBtn);

    mainLayout->addWidget(topPanel);

    QSplitter* splitter = new QSplitter(Qt::Horizontal);
    splitter->setHandleWidth(8);

    QGroupBox* tableGroup = new QGroupBox("Каталог инвентаря");
    QVBoxLayout* tableLayout = new QVBoxLayout(tableGroup);
    tableLayout->setContentsMargins(10, 12, 10, 10);

    tableWidget = new QTableWidget(0, 10);
    tableWidget->setHorizontalHeaderLabels({
        "ID", "Категория", "Производитель", "Наименование", "Тариф (₽/ч)", "Залог (₽)",
        "Характеристики", "Статус", "Арендатор", "Выдан"
    });
    tableWidget->setAlternatingRowColors(true);
    tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableWidget->setSortingEnabled(false);
    tableWidget->verticalHeader()->setVisible(false);
    tableWidget->verticalHeader()->setDefaultSectionSize(32);

    QHeaderView* header = tableWidget->horizontalHeader();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(3, QHeaderView::Stretch);
    header->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(7, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(8, QHeaderView::Interactive);
    header->setSectionResizeMode(9, QHeaderView::ResizeToContents);
    tableWidget->setColumnWidth(8, 165);

    tableLayout->addWidget(tableWidget);
    splitter->addWidget(tableGroup);

    QFrame* opsPanel = new QFrame();
    opsPanel->setObjectName("cardPanel");
    opsPanel->setMinimumWidth(320);
    opsPanel->setMaximumWidth(400);
    QVBoxLayout* opsLayout = new QVBoxLayout(opsPanel);
    opsLayout->setContentsMargins(14, 14, 14, 14);
    opsLayout->setSpacing(12);

    QGroupBox* selectedBox = new QGroupBox("Выбранная позиция");
    QVBoxLayout* selectedLayout = new QVBoxLayout(selectedBox);
    selectedInfoLabel = new QLabel("Выберите строку в таблице, чтобы выполнить действие.");
    selectedInfoLabel->setWordWrap(true);
    selectedInfoLabel->setObjectName("mutedLabel");
    selectedLayout->addWidget(selectedInfoLabel);
    opsLayout->addWidget(selectedBox);

    QGroupBox* actionsBox = new QGroupBox("Операции проката");
    QVBoxLayout* actionsLayout = new QVBoxLayout(actionsBox);
    actionsLayout->setSpacing(8);

    rentBtn = new QPushButton("Выдать в прокат");
    rentBtn->setObjectName("primaryBtn");

    returnBtn = new QPushButton("Оформить возврат и расчёт");
    returnBtn->setObjectName("accentBtn");

    removeBtn = new QPushButton("Списать инвентарь");
    removeBtn->setObjectName("dangerBtn");

    actionsLayout->addWidget(rentBtn);
    actionsLayout->addWidget(returnBtn);
    actionsLayout->addWidget(removeBtn);
    opsLayout->addWidget(actionsBox);

    opsLayout->addStretch();
    splitter->addWidget(opsPanel);
    splitter->setStretchFactor(0, 4);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter, 3);

    QGroupBox* logGroup = new QGroupBox("Журнал событий");
    QVBoxLayout* logLayout = new QVBoxLayout(logGroup);
    logLayout->setContentsMargins(10, 12, 10, 10);
    logLayout->setSpacing(6);

    logTextEdit = new QTextEdit();
    logTextEdit->setReadOnly(true);
    logTextEdit->setMinimumHeight(105);
    logTextEdit->setMaximumHeight(145);

    logLayout->addWidget(logTextEdit);
    mainLayout->addWidget(logGroup, 1);

    connect(removeBtn, &QPushButton::clicked, this, &MainWindow::onRemoveEquipment);
    connect(rentBtn, &QPushButton::clicked, this, &MainWindow::onRentEquipment);
    connect(returnBtn, &QPushButton::clicked, this, &MainWindow::onReturnEquipment);
    connect(historyBtn, &QPushButton::clicked, this, &MainWindow::onShowClientHistory);
    connect(sortPriceBtn, &QPushButton::clicked, this, &MainWindow::onSortByPrice);
    connect(searchEdit, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(filterStatusCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFilterChanged);
    connect(filterCategoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFilterChanged);
    connect(resetFilterBtn, &QPushButton::clicked, this, &MainWindow::onResetFilters);
    connect(tableWidget, &QTableWidget::itemSelectionChanged, this, &MainWindow::updateSelectionActions);
}

void MainWindow::setupEditPage(QWidget* page) {
    QVBoxLayout* mainLayout = new QVBoxLayout(page);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(12);

    QSplitter* splitter = new QSplitter(Qt::Horizontal);
    splitter->setHandleWidth(8);

    QGroupBox* editTableGroup = new QGroupBox("Редактирование позиций (нажмите на ячейку для правки или на «+» внизу для новой строки)");
    QVBoxLayout* tableLay = new QVBoxLayout(editTableGroup);
    tableLay->setContentsMargins(10, 12, 10, 10);
    tableLay->setSpacing(6);

    editTableWidget = new QTableWidget(0, 7);
    editTableWidget->setHorizontalHeaderLabels({
        "ID", "Категория", "Производитель", "Наименование", "Тариф (₽/ч)", "Залог (₽)", "Характеристики"
    });
    editTableWidget->setAlternatingRowColors(true);
    editTableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    editTableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    editTableWidget->setEditTriggers(QAbstractItemView::CurrentChanged | QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);
    editTableWidget->verticalHeader()->setVisible(false);
    editTableWidget->verticalHeader()->setDefaultSectionSize(34);

    QHeaderView* hdr = editTableWidget->horizontalHeader();
    hdr->setStretchLastSection(false);
    hdr->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(3, QHeaderView::Stretch);
    hdr->setSectionResizeMode(4, QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(5, QHeaderView::ResizeToContents);
    hdr->setSectionResizeMode(6, QHeaderView::ResizeToContents);

    editHintLabel = new QLabel("Совет: нажмите на ячейку любой позиции, чтобы изменить значение. Клик по строке «+» добавит новый инвентарь.");
    editHintLabel->setObjectName("mutedLabel");
    editHintLabel->setWordWrap(true);

    tableLay->addWidget(editTableWidget);
    tableLay->addWidget(editHintLabel);
    splitter->addWidget(editTableGroup);

    QFrame* addSideFrame = new QFrame();
    addSideFrame->setObjectName("cardPanel");
    addSideFrame->setMinimumWidth(340);
    addSideFrame->setMaximumWidth(420);
    QVBoxLayout* addSideLay = new QVBoxLayout(addSideFrame);
    addSideLay->setContentsMargins(14, 14, 14, 14);

    QGroupBox* addGroup = new QGroupBox("Добавить новый инвентарь");
    QFormLayout* formLayout = new QFormLayout(addGroup);
    formLayout->setSpacing(10);
    formLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    categoryCombo = new QComboBox();
    categoryCombo->addItems({"Зимний инвентарь", "Велоспорт", "Водный инвентарь"});
    categoryCombo->setFixedWidth(190);

    QWidget* manufacturerContainer = new QWidget();
    QVBoxLayout* mfgLay = new QVBoxLayout(manufacturerContainer);
    mfgLay->setContentsMargins(0, 0, 0, 0);
    mfgLay->setSpacing(4);

    manufacturerEdit = new QLineEdit();
    manufacturerEdit->setPlaceholderText("Например: Atomic, Burton, Merida");
    manufacturerErrorLabel = new QLabel("Укажите компанию-производителя.");
    manufacturerErrorLabel->setObjectName("errorLabel");
    manufacturerErrorLabel->setWordWrap(true);
    manufacturerErrorLabel->hide();
    mfgLay->addWidget(manufacturerEdit);
    mfgLay->addWidget(manufacturerErrorLabel);

    QWidget* nameContainer = new QWidget();
    QVBoxLayout* nameLay = new QVBoxLayout(nameContainer);
    nameLay->setContentsMargins(0, 0, 0, 0);
    nameLay->setSpacing(4);

    nameEdit = new QLineEdit();
    nameEdit->setPlaceholderText("Например: Горные лыжи Redster X9");
    nameErrorLabel = new QLabel("Заполните наименование инвентаря.");
    nameErrorLabel->setObjectName("errorLabel");
    nameErrorLabel->setWordWrap(true);
    nameErrorLabel->hide();
    nameLay->addWidget(nameEdit);
    nameLay->addWidget(nameErrorLabel);

    rateSpin = new QDoubleSpinBox();
    rateSpin->setRange(10.0, 50000.0);
    rateSpin->setDecimals(2);
    rateSpin->setValue(350.0);
    rateSpin->setSuffix(" ₽/ч");
    rateSpin->setFixedWidth(170);

    depositSpin = new QDoubleSpinBox();
    depositSpin->setRange(0.0, 200000.0);
    depositSpin->setDecimals(2);
    depositSpin->setValue(2000.0);
    depositSpin->setSuffix(" ₽");
    depositSpin->setFixedWidth(170);

    specificStack = new QStackedWidget();
    specificStack->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    specificStack->setFixedWidth(190);

    winterSizeSpin = new QSpinBox();
    winterSizeSpin->setRange(50, 250);
    winterSizeSpin->setValue(170);
    winterSizeSpin->setSuffix(" см");
    winterSizeSpin->setFixedWidth(170);

    cyclingMaterialCombo = new QComboBox();
    cyclingMaterialCombo->addItems({"Алюминий", "Карбон", "Сталь", "Титан"});
    cyclingMaterialCombo->setFixedWidth(190);

    waterJacketCheck = new QCheckBox("Спасжилет в комплекте");
    waterJacketCheck->setChecked(true);
    waterJacketCheck->setFixedWidth(190);

    specificStack->addWidget(winterSizeSpin);
    specificStack->addWidget(cyclingMaterialCombo);
    specificStack->addWidget(waterJacketCheck);
    specificStack->setFixedHeight(cyclingMaterialCombo->sizeHint().height());

    QPushButton* addBtn = new QPushButton("Добавить в каталог");
    addBtn->setObjectName("successBtn");

    formLayout->addRow("Категория:", categoryCombo);
    formLayout->addRow("Производитель:", manufacturerContainer);
    formLayout->addRow("Название:", nameContainer);
    formLayout->addRow("Тариф:", rateSpin);
    formLayout->addRow("Залог:", depositSpin);
    formLayout->addRow("Параметр:", specificStack);
    formLayout->addRow(addBtn);

    addSideLay->addWidget(addGroup);
    addSideLay->addStretch();
    splitter->addWidget(addSideFrame);

    splitter->setStretchFactor(0, 4);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter);

    connect(categoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onCategoryChanged);
    connect(manufacturerEdit, &QLineEdit::textChanged, this, [this]() {
        clearValidationError(manufacturerEdit, manufacturerErrorLabel);
    });
    connect(nameEdit, &QLineEdit::textChanged, this, [this]() {
        clearValidationError(nameEdit, nameErrorLabel);
    });
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddEquipment);
    connect(editTableWidget, &QTableWidget::itemChanged, this, &MainWindow::onEditTableItemChanged);
    connect(editTableWidget, &QTableWidget::cellClicked, this, &MainWindow::onEditTableCellClicked);
}

void MainWindow::setupCalendarPage(QWidget* page) {
    QVBoxLayout* mainLay = new QVBoxLayout(page);
    mainLay->setContentsMargins(0, 0, 0, 0);
    mainLay->setSpacing(10);

    QFrame* calTop = new QFrame();
    calTop->setObjectName("topPanel");
    QHBoxLayout* topLay = new QHBoxLayout(calTop);
    topLay->setContentsMargins(12, 10, 12, 10);
    topLay->setSpacing(8);

    QLabel* calTitle = new QLabel("Календарь аренды");
    calTitle->setStyleSheet("font-size: 16px; font-weight: 700; color: #0f172a;");

    calCategoryCombo = new QComboBox();
    calCategoryCombo->addItems({"Все категории", "Зимний инвентарь", "Велоспорт", "Водный инвентарь"});

    calSearchEdit = new QLineEdit();
    calSearchEdit->setPlaceholderText("Поиск по инвентарю или клиенту...");
    calSearchEdit->setClearButtonEnabled(true);

    QPushButton* prevBtn = new QPushButton("◀ 7 дн.");
    prevBtn->setObjectName("secondaryBtn");

    QPushButton* todayBtn = new QPushButton("Сегодня");
    todayBtn->setObjectName("secondaryBtn");

    QPushButton* nextBtn = new QPushButton("7 дн. ▶");
    nextBtn->setObjectName("secondaryBtn");

    calPeriodLabel = new QLabel();
    calPeriodLabel->setStyleSheet("font-weight: 600; color: #334155;");

    topLay->addWidget(calTitle);
    topLay->addSpacing(10);
    topLay->addWidget(new QLabel("Категория:"));
    topLay->addWidget(calCategoryCombo);
    topLay->addWidget(calSearchEdit, 2);
    topLay->addWidget(prevBtn);
    topLay->addWidget(todayBtn);
    topLay->addWidget(nextBtn);
    topLay->addWidget(calPeriodLabel);

    mainLay->addWidget(calTop);

    QGroupBox* gridBox = new QGroupBox("Занятость инвентаря по дням");
    QVBoxLayout* gridLay = new QVBoxLayout(gridBox);
    gridLay->setContentsMargins(10, 12, 10, 10);

    calendarTable = new QTableWidget(0, 1 + calendarDaysCount);
    calendarTable->setSelectionMode(QAbstractItemView::SingleSelection);
    calendarTable->setSelectionBehavior(QAbstractItemView::SelectItems);
    calendarTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    calendarTable->setAlternatingRowColors(false);
    calendarTable->verticalHeader()->setVisible(false);
    calendarTable->verticalHeader()->setDefaultSectionSize(44);
    calendarTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Fixed);
    calendarTable->setColumnWidth(0, 220);

    for (int d = 1; d <= calendarDaysCount; ++d) {
        calendarTable->horizontalHeader()->setSectionResizeMode(d, QHeaderView::Stretch);
    }

    gridLay->addWidget(calendarTable);
    mainLay->addWidget(gridBox, 1);

    connect(calCategoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::refreshCalendarTable);
    connect(calSearchEdit, &QLineEdit::textChanged, this, &MainWindow::refreshCalendarTable);
    connect(prevBtn, &QPushButton::clicked, this, [this]() { onShiftCalendarDays(-7); });
    connect(nextBtn, &QPushButton::clicked, this, [this]() { onShiftCalendarDays(7); });
    connect(todayBtn, &QPushButton::clicked, this, &MainWindow::onJumpCalendarToday);
}

void MainWindow::applyStylesheet() {
    setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #f4f6f9;
            color: #1e293b;
            font-size: 13px;
        }
        #topHeaderBar {
            background-color: #0f172a;
            border-bottom: 1px solid #1e293b;
        }
        #burgerBtn {
            background-color: #1e293b;
            color: #f8fafc;
            border: 1px solid #334155;
            border-radius: 6px;
            font-size: 16px;
            font-weight: 700;
            padding: 0px;
        }
        #burgerBtn:hover {
            background-color: #2563eb;
            border-color: #2563eb;
            color: #ffffff;
        }
        #appHeaderTitle {
            color: #f8fafc;
            font-size: 14px;
            font-weight: 700;
            letter-spacing: 0.6px;
            background-color: transparent;
        }
        #sideMenuFrame {
            background-color: #0f172a;
            border-right: 1px solid #1e293b;
        }
        #navList {
            background-color: #0f172a;
            border: none;
            color: #cbd5e1;
            font-size: 13px;
            font-weight: 600;
            outline: none;
        }
        #navList::item {
            background-color: transparent;
            padding: 10px 12px;
            margin-bottom: 4px;
            border-radius: 6px;
        }
        #navList::item:hover {
            background-color: #1e293b;
            color: #ffffff;
        }
        #navList::item:selected {
            background-color: #2563eb;
            color: #ffffff;
        }
        #topPanel, #cardPanel, QGroupBox {
            background-color: #ffffff;
            border: 1px solid #dbe2ea;
            border-radius: 8px;
        }
        QGroupBox {
            margin-top: 8px;
            padding-top: 10px;
            font-weight: 600;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 4px;
            color: #334155;
        }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QTextEdit {
            background-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 5px 8px;
            selection-background-color: #2563eb;
            selection-color: #ffffff;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, QTextEdit:focus {
            border-color: #2563eb;
        }
        QLineEdit[invalid="true"] {
            border: 1px solid #dc2626;
            background-color: #fef2f2;
        }
        #errorLabel {
            color: #dc2626;
            font-size: 12px;
            font-weight: 600;
            padding-left: 2px;
        }
        QTableWidget {
            background-color: #ffffff;
            alternate-background-color: #f8fafc;
            border: 1px solid #e2e8f0;
            border-radius: 6px;
            gridline-color: #e2e8f0;
        }
        QTableWidget::item:selected {
            background-color: #dbeafe;
            color: #0f172a;
        }
        QHeaderView::section {
            background-color: #f1f5f9;
            color: #334155;
            font-weight: 600;
            padding: 6px 8px;
            border: none;
            border-bottom: 1px solid #cbd5e1;
            border-right: 1px solid #e2e8f0;
        }
        QPushButton {
            border-radius: 6px;
            padding: 6px 12px;
            font-weight: 600;
            border: 1px solid transparent;
        }
        QPushButton:disabled {
            opacity: 0.45;
        }
        #secondaryBtn {
            background-color: #f8fafc;
            color: #1e293b;
            border-color: #cbd5e1;
        }
        #secondaryBtn:hover {
            background-color: #e2e8f0;
        }
        #primaryBtn {
            background-color: #2563eb;
            color: #ffffff;
        }
        #primaryBtn:hover {
            background-color: #1d4ed8;
        }
        #successBtn {
            background-color: #16a34a;
            color: #ffffff;
            padding: 8px 14px;
        }
        #successBtn:hover {
            background-color: #15803d;
        }
        #accentBtn {
            background-color: #d97706;
            color: #ffffff;
        }
        #accentBtn:hover {
            background-color: #b45309;
        }
        #dangerBtn {
            background-color: #dc2626;
            color: #ffffff;
        }
        #dangerBtn:hover {
            background-color: #b91c1c;
        }
        #mutedLabel {
            color: #64748b;
            font-weight: normal;
        }
    )");
}

void MainWindow::populateInitialData() {
    try {
        manager.addEquipment(std::make_shared<WinterEquipment>(1, "Burton", "Сноуборд Custom", 450.0, 2500.0, 158));
        manager.addEquipment(std::make_shared<WinterEquipment>(2, "Fischer", "Горные лыжи RC4", 500.0, 3000.0, 175));
        manager.addEquipment(std::make_shared<CyclingEquipment>(3, "Merida", "Горный велосипед Big.Seven", 300.0, 4000.0, "Алюминий"));
        manager.addEquipment(std::make_shared<WaterEquipment>(4, "Gladiator", "SUP-борд Origin 10.6", 600.0, 3500.0, true));
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка инициализации", e.what());
    }
}

void MainWindow::onNavChanged(int index) {
    pagesStack->setCurrentIndex(index);
    if (index == 0) {
        refreshRentalTable();
        refreshLogs();
        updateSelectionActions();
    } else if (index == 1) {
        refreshEditTable();
    } else if (index == 2) {
        refreshCalendarTable();
    }
}

void MainWindow::refreshAllViews() {
    flushNewLogsToFile();
    refreshRentalTable();
    refreshEditTable();
    refreshCalendarTable();
    refreshLogs();
}

void MainWindow::refreshRentalTable() {
    int selectedId = getSelectedEquipmentId(tableWidget);
    tableWidget->setRowCount(0);

    QString query = searchEdit->text().trimmed().toLower();
    int statusIdx = filterStatusCombo->currentIndex();
    QString selectedCategory = filterCategoryCombo->currentText();
    bool filterByCategory = (filterCategoryCombo->currentIndex() > 0);

    const auto& items = manager.getAll();
    int rowToSelect = -1;

    for (const auto& item : items) {
        if (statusIdx == 1 && item->getIsRented()) continue;
        if (statusIdx == 2 && !item->getIsRented()) continue;

        QString category = QString::fromStdString(item->getCategory());
        if (filterByCategory && category != selectedCategory) continue;

        QString manufacturer = QString::fromStdString(item->getManufacturer());
        QString name = QString::fromStdString(item->getName());
        QString renter = QString::fromStdString(item->getRenterName());
        if (!query.isEmpty() &&
            !manufacturer.toLower().contains(query) &&
            !name.toLower().contains(query) &&
            !renter.toLower().contains(query) &&
            !category.toLower().contains(query)) {
            continue;
        }

        int row = tableWidget->rowCount();
        tableWidget->insertRow(row);

        if (item->getId() == selectedId) {
            rowToSelect = row;
        }

        tableWidget->setItem(row, 0, new QTableWidgetItem(QString::number(item->getId())));
        tableWidget->setItem(row, 1, new QTableWidgetItem(category));
        tableWidget->setItem(row, 2, new QTableWidgetItem(manufacturer));
        tableWidget->setItem(row, 3, new QTableWidgetItem(name));
        tableWidget->setItem(row, 4, new QTableWidgetItem(QString::number(item->getHourlyRate(), 'f', 2)));
        tableWidget->setItem(row, 5, new QTableWidgetItem(QString::number(item->getDeposit(), 'f', 2)));
        tableWidget->setItem(row, 6, new QTableWidgetItem(QString::fromStdString(item->getSpecificInfo())));

        QTableWidgetItem* statusItem = new QTableWidgetItem(item->getIsRented() ? "В прокате" : "Свободен");
        statusItem->setForeground(item->getIsRented() ? QColor("#dc2626") : QColor("#15803d"));
        QFont font = statusItem->font();
        font.setBold(true);
        statusItem->setFont(font);
        tableWidget->setItem(row, 7, statusItem);

        tableWidget->setItem(row, 8, new QTableWidgetItem(renter));
        tableWidget->setItem(row, 9, new QTableWidgetItem(QString::fromStdString(item->getFormattedRentStart())));
    }

    if (rowToSelect >= 0) {
        tableWidget->selectRow(rowToSelect);
    }
    updateSelectionActions();
}

void MainWindow::refreshEditTable() {
    isPopulatingEditTable = true;
    editTableWidget->setRowCount(0);

    const auto& items = manager.getAll();
    for (const auto& item : items) {
        int row = editTableWidget->rowCount();
        editTableWidget->insertRow(row);

        QTableWidgetItem* idItem = new QTableWidgetItem(QString::number(item->getId()));
        idItem->setFlags(idItem->flags() & ~Qt::ItemIsEditable);
        idItem->setBackground(QColor("#f8fafc"));

        QTableWidgetItem* catItem = new QTableWidgetItem(QString::fromStdString(item->getCategory()));
        catItem->setFlags(catItem->flags() & ~Qt::ItemIsEditable);
        catItem->setBackground(QColor("#f8fafc"));

        editTableWidget->setItem(row, 0, idItem);
        editTableWidget->setItem(row, 1, catItem);
        editTableWidget->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(item->getManufacturer())));
        editTableWidget->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(item->getName())));
        editTableWidget->setItem(row, 4, new QTableWidgetItem(QString::number(item->getHourlyRate(), 'f', 2)));
        editTableWidget->setItem(row, 5, new QTableWidgetItem(QString::number(item->getDeposit(), 'f', 2)));
        editTableWidget->setItem(row, 6, new QTableWidgetItem(QString::fromStdString(item->getSpecificInfo())));
    }

    int plusRow = editTableWidget->rowCount();
    editTableWidget->insertRow(plusRow);

    QTableWidgetItem* plusCell = new QTableWidgetItem("+");
    plusCell->setTextAlignment(Qt::AlignCenter);
    QFont plusFont = plusCell->font();
    plusFont.setBold(true);
    plusFont.setPointSize(14);
    plusCell->setFont(plusFont);
    plusCell->setForeground(QColor("#15803d"));
    plusCell->setBackground(QColor("#f0fdf4"));
    plusCell->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

    QTableWidgetItem* addLabelCell = new QTableWidgetItem("Добавить новый инвентарь (нажмите «+» или заполните форму справа)");
    addLabelCell->setForeground(QColor("#15803d"));
    addLabelCell->setBackground(QColor("#f0fdf4"));
    QFont addFont = addLabelCell->font();
    addFont.setItalic(true);
    addFont.setBold(true);
    addLabelCell->setFont(addFont);
    addLabelCell->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);

    editTableWidget->setItem(plusRow, 0, plusCell);
    editTableWidget->setItem(plusRow, 1, addLabelCell);
    for (int col = 2; col < editTableWidget->columnCount(); ++col) {
        QTableWidgetItem* filler = new QTableWidgetItem("");
        filler->setBackground(QColor("#f0fdf4"));
        filler->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        editTableWidget->setItem(plusRow, col, filler);
    }

    isPopulatingEditTable = false;
}

void MainWindow::refreshCalendarTable() {
    calendarTable->setColumnCount(1 + calendarDaysCount);
    QStringList headers;
    headers << "Инвентарь";

    QDate today = QDate::currentDate();
    for (int d = 0; d < calendarDaysCount; ++d) {
        QDate dt = calendarStartDate.addDays(d);
        headers << dt.toString("dd.MM\nddd");
    }
    calendarTable->setHorizontalHeaderLabels(headers);

    calPeriodLabel->setText(
        QString("%1 — %2")
            .arg(calendarStartDate.toString("dd.MM.yyyy"))
            .arg(calendarStartDate.addDays(calendarDaysCount - 1).toString("dd.MM.yyyy"))
    );

    QString query = calSearchEdit->text().trimmed().toLower();
    bool filterByCat = (calCategoryCombo->currentIndex() > 0);
    QString selectedCat = calCategoryCombo->currentText();

    const auto& items = manager.getAll();
    const auto& records = manager.getTimelineRecords();

    std::vector<std::shared_ptr<SportEquipment>> filteredItems;
    for (const auto& item : items) {
        QString cat = QString::fromStdString(item->getCategory());
        if (filterByCat && cat != selectedCat) continue;

        QString title = QString("%1 %2")
                            .arg(QString::fromStdString(item->getManufacturer()))
                            .arg(QString::fromStdString(item->getName()));
        bool matchesItem = query.isEmpty() ||
                           title.toLower().contains(query) ||
                           cat.toLower().contains(query);

        bool matchesClient = false;
        if (!query.isEmpty()) {
            for (const auto& rec : records) {
                if (rec.equipmentId == item->getId() &&
                    QString::fromStdString(rec.clientName).toLower().contains(query)) {
                    matchesClient = true;
                    break;
                }
            }
        }

        if (matchesItem || matchesClient) {
            filteredItems.push_back(item);
        }
    }

    calendarTable->setRowCount(static_cast<int>(filteredItems.size()));

    for (size_t r = 0; r < filteredItems.size(); ++r) {
        const auto& item = filteredItems[r];
        int row = static_cast<int>(r);

        QTableWidgetItem* equipCell = new QTableWidgetItem(
            QString("#%1  %2 %3")
                .arg(item->getId())
                .arg(QString::fromStdString(item->getManufacturer()))
                .arg(QString::fromStdString(item->getName()))
        );
        equipCell->setToolTip(
            QString("%1 • %2 • %3 ₽/ч")
                .arg(QString::fromStdString(item->getCategory()))
                .arg(QString::fromStdString(item->getSpecificInfo()))
                .arg(item->getHourlyRate(), 0, 'f', 0)
        );
        QFont eFont = equipCell->font();
        eFont.setBold(true);
        equipCell->setFont(eFont);
        calendarTable->setItem(row, 0, equipCell);

        for (int d = 0; d < calendarDaysCount; ++d) {
            QDate dayDate = calendarStartDate.addDays(d);
            QDateTime dayStart(dayDate, QTime(0, 0, 0));
            QDateTime dayEnd = dayStart.addDays(1);
            qint64 dayStartSec = dayStart.toSecsSinceEpoch();
            qint64 dayEndSec = dayEnd.toSecsSinceEpoch();

            QTableWidgetItem* cell = new QTableWidgetItem("");
            bool isWeekend = (dayDate.dayOfWeek() == Qt::Saturday || dayDate.dayOfWeek() == Qt::Sunday);
            bool isToday = (dayDate == today);

            QColor baseBg = isToday ? QColor("#eff6ff") : (isWeekend ? QColor("#f1f5f9") : QColor("#ffffff"));
            cell->setBackground(baseBg);

            QStringList cellLabels;
            QStringList tooltips;
            bool hasActive = false;
            bool hasCompleted = false;

            for (const auto& rec : records) {
                if (rec.equipmentId != item->getId() || rec.startTimestamp == 0) continue;
                qint64 recStart = static_cast<qint64>(rec.startTimestamp);
                qint64 recEnd = static_cast<qint64>(rec.endTimestamp > 0 ? rec.endTimestamp : (rec.startTimestamp + 3600));
                if (recEnd <= recStart) recEnd = recStart + 3600;

                if (recStart < dayEndSec && recEnd > dayStartSec) {
                    if (!rec.completed) hasActive = true;
                    else hasCompleted = true;

                    QString cName = QString::fromStdString(rec.clientName);
                    QString startHM = QDateTime::fromSecsSinceEpoch(recStart).toString("HH:mm");
                    QString endHM = rec.completed
                        ? QDateTime::fromSecsSinceEpoch(recEnd).toString("HH:mm")
                        : "в прокате";

                    cellLabels << QString("%1 (%2–%3)").arg(cName, startHM, endHM);
                    tooltips << QString("Клиент: %1\nТел.: %2 | Email: %3\nС %4 по %5 (%6 ч., %7 ₽)")
                                    .arg(cName)
                                    .arg(QString::fromStdString(rec.clientPhone))
                                    .arg(QString::fromStdString(rec.clientEmail))
                                    .arg(QString::fromStdString(rec.startTimeStr))
                                    .arg(QString::fromStdString(rec.endTimeStr))
                                    .arg(rec.hours)
                                    .arg(rec.rentalCost, 0, 'f', 0);
                }
            }

            if (hasActive || hasCompleted) {
                cell->setText(cellLabels.join("\n"));
                cell->setToolTip(tooltips.join("\n\n"));
                if (hasActive) {
                    cell->setBackground(QColor("#16a34a"));
                    cell->setForeground(QColor("#ffffff"));
                } else {
                    cell->setBackground(QColor("#2563eb"));
                    cell->setForeground(QColor("#ffffff"));
                }
                QFont bFont = cell->font();
                bFont.setBold(true);
                bFont.setPointSize(11);
                cell->setFont(bFont);
            }

            calendarTable->setItem(row, 1 + d, cell);
        }
    }
}

void MainWindow::refreshLogs() {
    logTextEdit->clear();
    const auto& records = manager.getLogger().getRecords();
    for (const auto& rec : records) {
        logTextEdit->append(QString("[%1] %2").arg(rec.first, rec.second));
    }
}

void MainWindow::clearValidationError(QLineEdit* edit, QLabel* errorLabel) {
    if (errorLabel) errorLabel->hide();
    if (edit && edit->property("invalid").toBool()) {
        edit->setProperty("invalid", false);
        edit->style()->unpolish(edit);
        edit->style()->polish(edit);
    }
}

void MainWindow::showValidationError(QLineEdit* edit, QLabel* errorLabel, const QString& message) {
    if (errorLabel) {
        errorLabel->setText(message);
        errorLabel->show();
    }
    if (edit) {
        edit->setProperty("invalid", true);
        edit->style()->unpolish(edit);
        edit->style()->polish(edit);
    }
}

void MainWindow::updateSelectionActions() {
    int id = getSelectedEquipmentId(tableWidget);
    auto item = (id > 0) ? manager.findById(id) : nullptr;

    if (!item) {
        selectedInfoLabel->setText("Выберите строку в таблице, чтобы выполнить действие.");
        rentBtn->setEnabled(false);
        returnBtn->setEnabled(false);
        removeBtn->setEnabled(false);
        return;
    }

    bool isRented = item->getIsRented();
    QString statusHtml = isRented
        ? QString("В прокате у <b>%1</b><br>Тел.: %2<br>Email: %3")
              .arg(QString::fromStdString(item->getRenterName()).toHtmlEscaped())
              .arg(QString::fromStdString(item->getRenterPhone()).toHtmlEscaped())
              .arg(QString::fromStdString(item->getRenterEmail()).toHtmlEscaped())
        : "Свободен";

    selectedInfoLabel->setText(
        QString("<b>%1 %2</b> (ID #%3)<br>"
                "Категория: %4<br>"
                "Тариф: %5 ₽/ч • Залог: %6 ₽<br>"
                "Статус: %7")
            .arg(QString::fromStdString(item->getManufacturer()).toHtmlEscaped())
            .arg(QString::fromStdString(item->getName()).toHtmlEscaped())
            .arg(item->getId())
            .arg(QString::fromStdString(item->getCategory()).toHtmlEscaped())
            .arg(item->getHourlyRate(), 0, 'f', 2)
            .arg(item->getDeposit(), 0, 'f', 2)
            .arg(statusHtml)
    );

    rentBtn->setEnabled(!isRented);
    returnBtn->setEnabled(isRented);
    removeBtn->setEnabled(!isRented);
}

int MainWindow::getSelectedEquipmentId(QTableWidget* targetTable) const {
    QTableWidget* tbl = targetTable ? targetTable : tableWidget;
    int currentRow = tbl->currentRow();
    if (currentRow < 0 || !tbl->item(currentRow, 0)) return -1;
    bool ok = false;
    int id = tbl->item(currentRow, 0)->text().toInt(&ok);
    return ok ? id : -1;
}

QString MainWindow::getSelectedRenterName() const {
    int currentRow = tableWidget->currentRow();
    if (currentRow < 0 || !tableWidget->item(currentRow, 8)) return "";
    QString renter = tableWidget->item(currentRow, 8)->text().trimmed();
    return (renter == "-") ? "" : renter;
}

void MainWindow::onCategoryChanged(int index) {
    specificStack->setCurrentIndex(index);
    clearValidationError(manufacturerEdit, manufacturerErrorLabel);
    clearValidationError(nameEdit, nameErrorLabel);
}

void MainWindow::onAddEquipment() {
    QString rawManufacturer = manufacturerEdit->text().trimmed();
    QString rawName = nameEdit->text().trimmed();
    bool hasError = false;

    if (rawManufacturer.isEmpty()) {
        showValidationError(manufacturerEdit, manufacturerErrorLabel, "Укажите компанию-производителя.");
        hasError = true;
    } else {
        clearValidationError(manufacturerEdit, manufacturerErrorLabel);
    }

    if (rawName.isEmpty()) {
        showValidationError(nameEdit, nameErrorLabel, "Заполните наименование инвентаря.");
        hasError = true;
    } else {
        clearValidationError(nameEdit, nameErrorLabel);
    }

    if (hasError) {
        if (rawManufacturer.isEmpty()) manufacturerEdit->setFocus();
        else nameEdit->setFocus();
        return;
    }

    try {
        int id = manager.getNextId();
        std::string manufacturer = rawManufacturer.toStdString();
        std::string name = rawName.toStdString();
        double rate = rateSpin->value();
        double dep = depositSpin->value();
        int catIdx = categoryCombo->currentIndex();

        std::shared_ptr<SportEquipment> newItem;
        if (catIdx == 0) {
            newItem = std::make_shared<WinterEquipment>(id, manufacturer, name, rate, dep, winterSizeSpin->value());
        } else if (catIdx == 1) {
            std::string mat = cyclingMaterialCombo->currentText().toStdString();
            newItem = std::make_shared<CyclingEquipment>(id, manufacturer, name, rate, dep, mat);
        } else {
            newItem = std::make_shared<WaterEquipment>(id, manufacturer, name, rate, dep, waterJacketCheck->isChecked());
        }

        manager.addEquipment(newItem);
        manufacturerEdit->clear();
        nameEdit->clear();
        clearValidationError(manufacturerEdit, manufacturerErrorLabel);
        clearValidationError(nameEdit, nameErrorLabel);
        refreshAllViews();
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка добавления", e.what());
    }
}

void MainWindow::onEditTableCellClicked(int row, int) {
    int lastRow = editTableWidget->rowCount() - 1;
    if (lastRow >= 0 && row == lastRow) {
        QString mfg = manufacturerEdit->text().trimmed();
        QString nm = nameEdit->text().trimmed();
        if (mfg.isEmpty() || nm.isEmpty()) {
            manufacturerEdit->setFocus();
            if (mfg.isEmpty()) showValidationError(manufacturerEdit, manufacturerErrorLabel, "Укажите производителя.");
            if (nm.isEmpty()) showValidationError(nameEdit, nameErrorLabel, "Укажите наименование.");
            return;
        }
        onAddEquipment();
    }
}

void MainWindow::onEditTableItemChanged(QTableWidgetItem* item) {
    if (isPopulatingEditTable || !item) return;

    int row = item->row();
    int lastRow = editTableWidget->rowCount() - 1;
    if (row >= lastRow) return;

    QTableWidgetItem* idCell = editTableWidget->item(row, 0);
    if (!idCell) return;
    int id = idCell->text().toInt();
    auto eq = manager.findById(id);
    if (!eq) return;

    QString mfgStr = editTableWidget->item(row, 2) ? editTableWidget->item(row, 2)->text().trimmed() : "";
    QString nameStr = editTableWidget->item(row, 3) ? editTableWidget->item(row, 3)->text().trimmed() : "";
    QString rateStr = editTableWidget->item(row, 4) ? editTableWidget->item(row, 4)->text().trimmed() : "";
    QString depStr = editTableWidget->item(row, 5) ? editTableWidget->item(row, 5)->text().trimmed() : "";
    QString specStr = editTableWidget->item(row, 6) ? editTableWidget->item(row, 6)->text().trimmed() : "";

    rateStr.replace(',', '.');
    depStr.replace(',', '.');

    bool rateOk = false;
    bool depOk = false;
    double rateVal = rateStr.toDouble(&rateOk);
    double depVal = depStr.toDouble(&depOk);

    try {
        if (!rateOk || rateVal <= 0.0) {
            throw InvalidDataException("Тариф должен быть положительным числом.");
        }
        if (!depOk || depVal < 0.0) {
            throw InvalidDataException("Залог не может быть отрицательным числом.");
        }

        manager.updateEquipment(
            id,
            mfgStr.toStdString(),
            nameStr.toStdString(),
            rateVal,
            depVal,
            specStr.toStdString()
        );
        flushNewLogsToFile();
        refreshRentalTable();
        refreshCalendarTable();
        refreshLogs();
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка редактирования", e.what());
        refreshEditTable();
    }
}

void MainWindow::onRemoveEquipment() {
    int id = getSelectedEquipmentId(tableWidget);
    if (id < 0) {
        QMessageBox::information(this, "Внимание", "Выберите позицию в таблице для списания.");
        return;
    }

    auto item = manager.findById(id);
    if (item) {
        QMessageBox confirmBox(this);
        confirmBox.setWindowTitle("Подтверждение списания");
        confirmBox.setIcon(QMessageBox::Question);
        confirmBox.setText(QString("Списать и удалить позицию «%1 %2» (ID #%3)?")
                               .arg(QString::fromStdString(item->getManufacturer()),
                                    QString::fromStdString(item->getName()),
                                    QString::number(id)));
        QPushButton* yesBtn = confirmBox.addButton("Да", QMessageBox::YesRole);
        QPushButton* noBtn = confirmBox.addButton("Нет", QMessageBox::NoRole);
        confirmBox.setDefaultButton(noBtn);
        confirmBox.exec();

        if (confirmBox.clickedButton() != yesBtn) return;
    }

    try {
        manager.removeEquipment(id);
        refreshAllViews();
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка удаления", e.what());
    }
}

void MainWindow::onRentEquipment() {
    int id = getSelectedEquipmentId(tableWidget);
    auto item = (id > 0) ? manager.findById(id) : nullptr;
    if (!item) {
        QMessageBox::information(this, "Внимание", "Выберите свободный инвентарь в таблице.");
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle("Выдача инвентаря в прокат");
    dlg.resize(520, 410);
    dlg.setMinimumSize(490, 390);
    dlg.setStyleSheet(R"(
        QDialog {
            background-color: #ffffff;
        }
        QLabel {
            font-size: 14px;
        }
        QLineEdit, QSpinBox {
            font-size: 14px;
            min-height: 32px;
            padding: 6px 10px;
        }
        QLineEdit[invalid="true"] {
            border: 1px solid #dc2626;
            background-color: #fef2f2;
        }
        #errorLabel {
            color: #dc2626;
            font-size: 12px;
            font-weight: 600;
        }
        QPushButton {
            font-size: 14px;
            min-height: 34px;
            padding: 6px 16px;
        }
    )");

    QVBoxLayout* mainLay = new QVBoxLayout(&dlg);
    mainLay->setContentsMargins(20, 18, 20, 18);
    mainLay->setSpacing(14);

    QFormLayout* form = new QFormLayout();
    form->setSpacing(12);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    QLabel* itemTitle = new QLabel(QString("<b>%1 %2</b> (залог: %3 ₽)")
                                     .arg(QString::fromStdString(item->getManufacturer()).toHtmlEscaped())
                                     .arg(QString::fromStdString(item->getName()).toHtmlEscaped())
                                     .arg(item->getDeposit(), 0, 'f', 2));
    itemTitle->setWordWrap(true);

    auto makeValidatedField = [&dlg](const QString& placeholder, const QString& errMsg,
                                     QLineEdit*& outEdit, QLabel*& outErr) -> QWidget* {
        QWidget* box = new QWidget(&dlg);
        QVBoxLayout* lay = new QVBoxLayout(box);
        lay->setContentsMargins(0, 0, 0, 0);
        lay->setSpacing(4);

        outEdit = new QLineEdit(&dlg);
        outEdit->setPlaceholderText(placeholder);

        outErr = new QLabel(errMsg, &dlg);
        outErr->setObjectName("errorLabel");
        outErr->hide();

        lay->addWidget(outEdit);
        lay->addWidget(outErr);
        return box;
    };

    QLineEdit* clientInput = nullptr;
    QLabel* clientError = nullptr;
    QWidget* clientBox = makeValidatedField("Введите ФИО клиента", "Укажите ФИО клиента.", clientInput, clientError);

    QLineEdit* phoneInput = nullptr;
    QLabel* phoneError = nullptr;
    QWidget* phoneBox = makeValidatedField("+7 (999) 123-45-67", "Укажите корректный номер телефона.", phoneInput, phoneError);

    QLineEdit* emailInput = nullptr;
    QLabel* emailError = nullptr;
    QWidget* emailBox = makeValidatedField("client@example.com", "Укажите корректную электронную почту.", emailInput, emailError);

    connect(clientInput, &QLineEdit::editingFinished, &dlg, [this, clientInput, phoneInput, emailInput]() {
        QString name = clientInput->text().trimmed();
        if (name.isEmpty()) return;
        ClientInfo info = manager.getClientInfo(name.toStdString());
        if (!info.phone.empty() && phoneInput->text().trimmed().isEmpty()) {
            phoneInput->setText(QString::fromStdString(info.phone));
        }
        if (!info.email.empty() && emailInput->text().trimmed().isEmpty()) {
            emailInput->setText(QString::fromStdString(info.email));
        }
    });

    QSpinBox* hoursInput = new QSpinBox(&dlg);
    hoursInput->setRange(1, 168);
    hoursInput->setValue(2);
    hoursInput->setSuffix(" ч.");

    QLabel* estCostLabel = new QLabel(&dlg);
    auto updateCostPreview = [item, hoursInput, estCostLabel]() {
        try {
            double cost = item->calculateRentalCost(hoursInput->value());
            estCostLabel->setText(QString("<b>%1 ₽</b>").arg(cost, 0, 'f', 2));
        } catch (...) {
            estCostLabel->setText("—");
        }
    };
    updateCostPreview();
    connect(hoursInput, QOverload<int>::of(&QSpinBox::valueChanged), &dlg, [updateCostPreview](int) {
        updateCostPreview();
    });

    form->addRow("Инвентарь:", itemTitle);
    form->addRow("ФИО клиента:", clientBox);
    form->addRow("Телефон:", phoneBox);
    form->addRow("Эл. почта:", emailBox);
    form->addRow("Срок:", hoursInput);
    form->addRow("Расчётная сумма:", estCostLabel);
    mainLay->addLayout(form);

    mainLay->addStretch();

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    buttons->button(QDialogButtonBox::Ok)->setText("Выдать");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");

    auto clearDlgErr = [](QLineEdit* edit, QLabel* err) {
        err->hide();
        if (edit->property("invalid").toBool()) {
            edit->setProperty("invalid", false);
            edit->style()->unpolish(edit);
            edit->style()->polish(edit);
        }
    };
    auto setDlgErr = [](QLineEdit* edit, QLabel* err, const QString& text) {
        err->setText(text);
        err->show();
        edit->setProperty("invalid", true);
        edit->style()->unpolish(edit);
        edit->style()->polish(edit);
    };

    connect(clientInput, &QLineEdit::textChanged, &dlg, [=](const QString&) { clearDlgErr(clientInput, clientError); });
    connect(phoneInput, &QLineEdit::textChanged, &dlg, [=](const QString&) { clearDlgErr(phoneInput, phoneError); });
    connect(emailInput, &QLineEdit::textChanged, &dlg, [=](const QString&) { clearDlgErr(emailInput, emailError); });

    connect(buttons, &QDialogButtonBox::accepted, &dlg, [=, &dlg]() {
        QString cName = clientInput->text().trimmed();
        QString cPhone = phoneInput->text().trimmed();
        QString cEmail = emailInput->text().trimmed();
        bool invalid = false;

        if (cName.isEmpty()) {
            setDlgErr(clientInput, clientError, "Укажите ФИО клиента.");
            invalid = true;
        }

        static const QRegularExpression phoneRegex(R"(^\+?[0-9\s\-\(\)]{7,20}$)");
        if (cPhone.isEmpty()) {
            setDlgErr(phoneInput, phoneError, "Укажите номер телефона.");
            invalid = true;
        } else if (!phoneRegex.match(cPhone).hasMatch()) {
            setDlgErr(phoneInput, phoneError, "Некорректный формат телефона.");
            invalid = true;
        }

        static const QRegularExpression emailRegex(R"(^[^\s@]+@[^\s@]+\.[^\s@]+$)");
        if (cEmail.isEmpty()) {
            setDlgErr(emailInput, emailError, "Укажите электронную почту.");
            invalid = true;
        } else if (!emailRegex.match(cEmail).hasMatch()) {
            setDlgErr(emailInput, emailError, "Некорректный формат электронной почты.");
            invalid = true;
        }

        if (invalid) return;
        dlg.accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    mainLay->addWidget(buttons);

    if (dlg.exec() != QDialog::Accepted) return;

    try {
        manager.rentEquipment(
            id,
            clientInput->text().trimmed().toStdString(),
            phoneInput->text().trimmed().toStdString(),
            emailInput->text().trimmed().toStdString(),
            hoursInput->value()
        );
        refreshAllViews();
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка проката", e.what());
    }
}

void MainWindow::onReturnEquipment() {
    int id = getSelectedEquipmentId(tableWidget);
    auto item = (id > 0) ? manager.findById(id) : nullptr;
    if (!item) {
        QMessageBox::information(this, "Внимание", "Выберите инвентарь, находящийся в прокате.");
        return;
    }

    int suggestedHours = manager.estimateElapsedHours(id);

    QDialog dlg(this);
    dlg.setWindowTitle("Приёмка инвентаря и расчёт");
    dlg.resize(520, 390);
    dlg.setMinimumSize(490, 360);
    dlg.setStyleSheet(R"(
        QDialog {
            background-color: #ffffff;
        }
        QLabel {
            font-size: 14px;
        }
        QSpinBox {
            font-size: 14px;
            min-height: 32px;
            padding: 6px 10px;
        }
        QPushButton {
            font-size: 14px;
            min-height: 34px;
            padding: 6px 16px;
        }
    )");

    QVBoxLayout* mainLay = new QVBoxLayout(&dlg);
    mainLay->setContentsMargins(20, 18, 20, 18);
    mainLay->setSpacing(14);

    QFormLayout* form = new QFormLayout();
    form->setSpacing(12);
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);

    QLabel* itemLbl = new QLabel(QString("<b>%1 %2</b>")
                                   .arg(QString::fromStdString(item->getManufacturer()).toHtmlEscaped())
                                   .arg(QString::fromStdString(item->getName()).toHtmlEscaped()));
    itemLbl->setWordWrap(true);
    QLabel* clientLbl = new QLabel(QString("%1 (%2, %3)")
                                     .arg(QString::fromStdString(item->getRenterName()).toHtmlEscaped())
                                     .arg(QString::fromStdString(item->getRenterPhone()).toHtmlEscaped())
                                     .arg(QString::fromStdString(item->getRenterEmail()).toHtmlEscaped()));
    clientLbl->setWordWrap(true);
    QLabel* depositLbl = new QLabel(QString("%1 ₽").arg(item->getDeposit(), 0, 'f', 2));

    QSpinBox* hoursSpin = new QSpinBox(&dlg);
    hoursSpin->setRange(1, 500);
    hoursSpin->setValue(suggestedHours);
    hoursSpin->setSuffix(" ч.");

    QLabel* rentalCostLbl = new QLabel(&dlg);
    QLabel* settlementLbl = new QLabel(&dlg);
    settlementLbl->setWordWrap(true);

    auto refreshCalc = [item, hoursSpin, rentalCostLbl, settlementLbl]() {
        double cost = item->calculateRentalCost(hoursSpin->value());
        double dep = item->getDeposit();
        rentalCostLbl->setText(QString("<b>%1 ₽</b>").arg(cost, 0, 'f', 2));
        if (cost > dep) {
            settlementLbl->setText(QString("<span style='color:#dc2626;font-weight:600;'>К доплате сверх залога: %1 ₽</span>")
                                       .arg(cost - dep, 0, 'f', 2));
        } else {
            settlementLbl->setText(QString("<span style='color:#15803d;font-weight:600;'>Вернуть из залога: %1 ₽</span>")
                                       .arg(dep - cost, 0, 'f', 2));
        }
    };
    refreshCalc();
    connect(hoursSpin, QOverload<int>::of(&QSpinBox::valueChanged), &dlg, [refreshCalc](int) {
        refreshCalc();
    });

    form->addRow("Инвентарь:", itemLbl);
    form->addRow("Арендатор:", clientLbl);
    form->addRow("Внесённый залог:", depositLbl);
    form->addRow("Фактическое время:", hoursSpin);
    form->addRow("Стоимость аренды:", rentalCostLbl);
    form->addRow("Итог расчёта:", settlementLbl);
    mainLay->addLayout(form);

    mainLay->addStretch();

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    buttons->button(QDialogButtonBox::Ok)->setText("Принять возврат");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    connect(buttons, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    mainLay->addWidget(buttons);

    if (dlg.exec() != QDialog::Accepted) return;

    try {
        ReturnSummary summary = manager.returnEquipment(id, hoursSpin->value());
        refreshAllViews();

        QString msg = QString("Инвентарь принят.\n"
                              "Фактическое время: %1 ч.\n"
                              "Стоимость аренды: %2 ₽\n"
                              "Внесённый залог: %3 ₽\n")
                          .arg(summary.calculatedHours)
                          .arg(summary.rentalCost, 0, 'f', 2)
                          .arg(summary.deposit, 0, 'f', 2);

        if (summary.extraPayment > 0.0) {
            msg += QString("К доплате сверх залога: %1 ₽").arg(summary.extraPayment, 0, 'f', 2);
        } else {
            msg += QString("Вернуть клиенту из залога: %1 ₽").arg(summary.depositRefund, 0, 'f', 2);
        }

        QMessageBox::information(this, "Расчёт возврата", msg);
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка возврата", e.what());
    }
}

void MainWindow::onShowClientHistory() {
    auto clients = manager.getKnownClients();
    if (clients.empty()) {
        QMessageBox::information(this, "История клиентов", "История прокатов по клиентам пока пуста.");
        return;
    }

    QStringList clientList;
    int defaultIndex = 0;
    QString currentRenter = getSelectedRenterName();

    for (size_t i = 0; i < clients.size(); ++i) {
        QString qClient = QString::fromStdString(clients[i]);
        clientList << qClient;
        if (!currentRenter.isEmpty() && qClient == currentRenter) {
            defaultIndex = static_cast<int>(i);
        }
    }

    bool ok = false;
    QString chosenClient = QInputDialog::getItem(this, "История клиента",
                                               "Выберите клиента:", clientList, defaultIndex, false, &ok);
    if (!ok || chosenClient.isEmpty()) return;

    auto records = manager.getClientHistory(chosenClient.toStdString());
    ClientInfo info = manager.getClientInfo(chosenClient.toStdString());

    QDialog dlg(this);
    dlg.setWindowTitle("История проката: " + chosenClient);
    dlg.resize(900, 440);
    QVBoxLayout* layout = new QVBoxLayout(&dlg);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(10);

    QLabel* clientHeader = new QLabel(
        QString("<b>Клиент:</b> %1 &nbsp;&nbsp;|&nbsp;&nbsp; <b>Телефон:</b> %2 &nbsp;&nbsp;|&nbsp;&nbsp; <b>Эл. почта:</b> %3")
            .arg(chosenClient.toHtmlEscaped())
            .arg(QString::fromStdString(info.phone.empty() ? "-" : info.phone).toHtmlEscaped())
            .arg(QString::fromStdString(info.email.empty() ? "-" : info.email).toHtmlEscaped())
    );
    clientHeader->setStyleSheet("background-color: #ffffff; border: 1px solid #dbe2ea; border-radius: 6px; padding: 8px 12px;");
    layout->addWidget(clientHeader);

    QTableWidget* histTable = new QTableWidget(static_cast<int>(records.size()), 7, &dlg);
    histTable->setHorizontalHeaderLabels({
        "ID инв.", "Инвентарь", "Выдан", "Возврат", "Часов", "Залог (₽)", "Сумма (₽)"
    });
    histTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    histTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    histTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    histTable->setAlternatingRowColors(true);

    for (size_t i = 0; i < records.size(); ++i) {
        const auto& r = records[i];
        int row = static_cast<int>(i);
        histTable->setItem(row, 0, new QTableWidgetItem(QString::number(r.equipmentId)));
        histTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(r.equipmentTitle)));
        histTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(r.startTimeStr)));
        histTable->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(r.endTimeStr)));
        histTable->setItem(row, 4, new QTableWidgetItem(QString::number(r.hours)));
        histTable->setItem(row, 5, new QTableWidgetItem(QString::number(r.deposit, 'f', 2)));
        histTable->setItem(row, 6, new QTableWidgetItem(QString::number(r.rentalCost, 'f', 2)));
    }

    layout->addWidget(histTable);
    QPushButton* closeBtn = new QPushButton("Закрыть", &dlg);
    closeBtn->setObjectName("secondaryBtn");
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    layout->addWidget(closeBtn);
    dlg.exec();
}

void MainWindow::onSortByPrice() {
    manager.sortByPrice(sortAscending);
    sortPriceBtn->setText(sortAscending ? "Цена ↓" : "Цена ↑");
    sortAscending = !sortAscending;
    refreshRentalTable();
    refreshEditTable();
}

void MainWindow::onFilterChanged() {
    refreshRentalTable();
}

void MainWindow::onResetFilters() {
    searchEdit->clear();
    filterStatusCombo->setCurrentIndex(0);
    filterCategoryCombo->setCurrentIndex(0);
    refreshRentalTable();
}

void MainWindow::onShiftCalendarDays(int deltaDays) {
    calendarStartDate = calendarStartDate.addDays(deltaDays);
    refreshCalendarTable();
}

void MainWindow::onJumpCalendarToday() {
    calendarStartDate = QDate::currentDate().addDays(-2);
    refreshCalendarTable();
}