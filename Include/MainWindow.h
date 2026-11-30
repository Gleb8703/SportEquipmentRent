#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QPushButton>
#include <QTextEdit>
#include <QLabel>
#include <QStackedWidget>
#include <QListWidget>
#include <QFrame>
#include <QDate>
#include <QCloseEvent>
#include "RentalManager.h"
#include "FileManager.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onToggleMenu();
    void onNavChanged(int index);
    void onCategoryChanged(int index);
    void onAddEquipment();
    void onRemoveEquipment();
    void onRentEquipment();
    void onReturnEquipment();
    void onShowClientHistory();
    void onSortByPrice();
    void onFilterChanged();
    void onResetFilters();
    void onCreateReport();
    void onEditTableItemChanged(QTableWidgetItem* item);
    void onEditTableCellClicked(int row, int column);
    void onShiftCalendarDays(int deltaDays);
    void onJumpCalendarToday();

private:
    RentalManager manager;
    FileManager fileManager;
    bool sortAscending = true;
    bool isPopulatingEditTable = false;
    size_t lastFlushedLogCount = 0;

    // Кнопка открытия/скрытия меню и боковая панель
    QPushButton* menuToggleBtn;
    QFrame* sideMenuFrame;
    QListWidget* navList;
    QStackedWidget* pagesStack;

    // --- Страница 1: Прокат и каталог ---
    QLineEdit* searchEdit;
    QComboBox* filterStatusCombo;
    QComboBox* filterCategoryCombo;
    QPushButton* sortPriceBtn;
    QTableWidget* tableWidget;
    QLabel* selectedInfoLabel;
    QPushButton* rentBtn;
    QPushButton* returnBtn;
    QPushButton* removeBtn;
    QTextEdit* logTextEdit;

    // --- Страница 2: Редактирование и добавление ---
    QTableWidget* editTableWidget;
    QLabel* editHintLabel;
    QComboBox* categoryCombo;
    QLineEdit* manufacturerEdit;
    QLabel* manufacturerErrorLabel;
    QLineEdit* nameEdit;
    QLabel* nameErrorLabel;
    QDoubleSpinBox* rateSpin;
    QDoubleSpinBox* depositSpin;
    QStackedWidget* specificStack;
    QSpinBox* winterSizeSpin;
    QComboBox* cyclingMaterialCombo;
    QCheckBox* waterJacketCheck;

    // --- Страница 3: Календарь аренды ---
    QDate calendarStartDate;
    int calendarDaysCount = 14;
    QComboBox* calCategoryCombo;
    QLineEdit* calSearchEdit;
    QLabel* calPeriodLabel;
    QTableWidget* calendarTable;

    void setupUI();
    void setupRentalPage(QWidget* page);
    void setupEditPage(QWidget* page);
    void setupCalendarPage(QWidget* page);
    void applyStylesheet();
    void populateInitialData();
    void loadPersistentState();
    void savePersistentState(bool showErrorPopup);
    void flushNewLogsToFile();

    void refreshAllViews();
    void refreshRentalTable();
    void refreshEditTable();
    void refreshCalendarTable();
    void refreshLogs();

    void clearValidationError(QLineEdit* edit, QLabel* errorLabel);
    void showValidationError(QLineEdit* edit, QLabel* errorLabel, const QString& message);
    void updateSelectionActions();
    int getSelectedEquipmentId(QTableWidget* targetTable = nullptr) const;
    QString getSelectedRenterName() const;
};

#endif // MAINWINDOW_H