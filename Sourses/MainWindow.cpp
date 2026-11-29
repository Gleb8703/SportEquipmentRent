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

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setupUI();
    applyStylesheet();
    populateInitialData();
    refreshTable();
    refreshLogs();
    updateSelectionActions();
}

void MainWindow::setupUI() {
    setWindowTitle("Система управления пунктом проката спортивного инвентаря");
    resize(1340, 760);
    setMinimumSize(1080, 620);

    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(14, 14, 14, 14);
    mainLayout->setSpacing(12);

    // --- Верхняя панель поиска, фильтрации и действий ---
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

    QFrame* divider = new QFrame();
    divider->setFrameShape(QFrame::VLine);
    divider->setFrameShadow(QFrame::Sunken);

    QPushButton* loadBtn = new QPushButton("Открыть");
    loadBtn->setObjectName("secondaryBtn");

    QPushButton* saveBtn = new QPushButton("Сохранить");
    saveBtn->setObjectName("primaryBtn");

    topBar->addWidget(new QLabel("Поиск:"));
    topBar->addWidget(searchEdit, 2);
    topBar->addWidget(new QLabel("Статус:"));
    topBar->addWidget(filterStatusCombo, 1);
    topBar->addWidget(new QLabel("Категория:"));
    topBar->addWidget(filterCategoryCombo, 1);
    topBar->addWidget(resetFilterBtn);
    topBar->addWidget(sortPriceBtn);
    topBar->addWidget(historyBtn);
    topBar->addWidget(divider);
    topBar->addWidget(loadBtn);
    topBar->addWidget(saveBtn);

    mainLayout->addWidget(topPanel);

    // --- Центральная область: таблица слева, вкладки управления справа ---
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

    // Правая панель с вкладками
    rightTabs = new QTabWidget();
    rightTabs->setMinimumWidth(350);
    rightTabs->setMaximumWidth(450);

    // Вкладка 1: Операции с выбранной позицией
    QWidget* opsTab = new QWidget();
    QVBoxLayout* opsLayout = new QVBoxLayout(opsTab);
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
    rightTabs->addTab(opsTab, "Операции");

    // Вкладка 2: Добавление нового инвентаря
    QWidget* addTab = new QWidget();
    QVBoxLayout* addTabLayout = new QVBoxLayout(addTab);
    addTabLayout->setContentsMargins(14, 14, 14, 14);

    QGroupBox* addGroup = new QGroupBox("Карточка нового инвентаря");
    QFormLayout* formLayout = new QFormLayout(addGroup);
    formLayout->setSpacing(10);
    formLayout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);

    categoryCombo = new QComboBox();
    categoryCombo->addItems({"Зимний инвентарь", "Велоспорт", "Водный инвентарь"});
    categoryCombo->setFixedWidth(190);

    // Поле: Производитель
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

    // Поле: Наименование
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

    addTabLayout->addWidget(addGroup);
    addTabLayout->addStretch();
    rightTabs->addTab(addTab, "Добавить");

    splitter->addWidget(rightTabs);
    splitter->setStretchFactor(0, 4);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter, 3);

    // --- Нижняя панель: журнал событий ---
    QGroupBox* logGroup = new QGroupBox("Журнал событий");
    QVBoxLayout* logLayout = new QVBoxLayout(logGroup);
    logLayout->setContentsMargins(10, 12, 10, 10);
    logLayout->setSpacing(6);

    logTextEdit = new QTextEdit();
    logTextEdit->setReadOnly(true);
    logTextEdit->setMinimumHeight(110);
    logTextEdit->setMaximumHeight(150);

    logLayout->addWidget(logTextEdit);
    mainLayout->addWidget(logGroup, 1);

    // --- Подключение сигналов ---
    connect(categoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onCategoryChanged);
    connect(manufacturerEdit, &QLineEdit::textChanged, this, [this]() {
        clearValidationError(manufacturerEdit, manufacturerErrorLabel);
    });
    connect(nameEdit, &QLineEdit::textChanged, this, [this]() {
        clearValidationError(nameEdit, nameErrorLabel);
    });
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddEquipment);
    connect(removeBtn, &QPushButton::clicked, this, &MainWindow::onRemoveEquipment);
    connect(rentBtn, &QPushButton::clicked, this, &MainWindow::onRentEquipment);
    connect(returnBtn, &QPushButton::clicked, this, &MainWindow::onReturnEquipment);
    connect(historyBtn, &QPushButton::clicked, this, &MainWindow::onShowClientHistory);
    connect(sortPriceBtn, &QPushButton::clicked, this, &MainWindow::onSortByPrice);
    connect(searchEdit, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(filterStatusCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFilterChanged);
    connect(filterCategoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFilterChanged);
    connect(resetFilterBtn, &QPushButton::clicked, this, &MainWindow::onResetFilters);
    connect(saveBtn, &QPushButton::clicked, this, &MainWindow::onSaveFile);
    connect(loadBtn, &QPushButton::clicked, this, &MainWindow::onLoadFile);
    connect(tableWidget, &QTableWidget::itemSelectionChanged, this, &MainWindow::updateSelectionActions);
}

void MainWindow::applyStylesheet() {
    setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #f4f6f9;
            color: #1e293b;
            font-size: 13px;
        }
        #topPanel, QGroupBox {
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
        QTabWidget::pane {
            background-color: #ffffff;
            border: 1px solid #dbe2ea;
            border-radius: 8px;
            top: -1px;
        }
        QTabBar::tab {
            background-color: #e2e8f0;
            color: #475569;
            padding: 7px 14px;
            margin-right: 4px;
            border-top-left-radius: 6px;
            border-top-right-radius: 6px;
            font-weight: 600;
        }
        QTabBar::tab:selected {
            background-color: #ffffff;
            color: #0f172a;
            border: 1px solid #dbe2ea;
            border-bottom-color: #ffffff;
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

void MainWindow::refreshTable() {
    int selectedId = getSelectedEquipmentId();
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
    int id = getSelectedEquipmentId();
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

int MainWindow::getSelectedEquipmentId() const {
    int currentRow = tableWidget->currentRow();
    if (currentRow < 0 || !tableWidget->item(currentRow, 0)) return -1;
    return tableWidget->item(currentRow, 0)->text().toInt();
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
        refreshTable();
        refreshLogs();
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка добавления", e.what());
    }
}

void MainWindow::onRemoveEquipment() {
    int id = getSelectedEquipmentId();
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
        refreshTable();
        refreshLogs();
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка удаления", e.what());
    }
}

void MainWindow::onRentEquipment() {
    int id = getSelectedEquipmentId();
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

    // Автоподстановка контактов, если клиент уже есть в базе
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
        refreshTable();
        refreshLogs();
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка проката", e.what());
    }
}

void MainWindow::onReturnEquipment() {
    int id = getSelectedEquipmentId();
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
        refreshTable();
        refreshLogs();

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
    refreshTable();
}

void MainWindow::onFilterChanged() {
    refreshTable();
}

void MainWindow::onResetFilters() {
    searchEdit->clear();
    filterStatusCombo->setCurrentIndex(0);
    filterCategoryCombo->setCurrentIndex(0);
    refreshTable();
}

void MainWindow::onSaveFile() {
    QString fileName = QFileDialog::getSaveFileName(this, "Сохранить базу проката", "", "Текстовые файлы (*.txt *.csv);;Все файлы (*)");
    if (fileName.isEmpty()) return;

    try {
        manager.saveToFile(fileName.toStdString());
        refreshLogs();
        QMessageBox::information(this, "Успех", "Данные безопасно сохранены в файл.");
    } catch (const FileIOException& e) {
        QMessageBox::critical(this, "Ошибка сохранения", e.what());
    }
}

void MainWindow::onLoadFile() {
    QString fileName = QFileDialog::getOpenFileName(this, "Загрузить базу проката", "", "Текстовые файлы (*.txt *.csv);;Все файлы (*)");
    if (fileName.isEmpty()) return;

    try {
        manager.loadFromFile(fileName.toStdString());
        refreshTable();
        refreshLogs();
        QMessageBox::information(this, "Успех", "Данные успешно загружены из файла.");
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка загрузки", e.what());
    }
}