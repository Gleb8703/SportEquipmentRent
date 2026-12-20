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
#include <memory>
#include <vector>
#include <utility>
#include "RentalService.h"
#include "AuthService.h"
#include "WeatherService.h"

class CategoryPieChartWidget;
class MonthlyRevenueChartWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;
    explicit MainWindow(std::shared_ptr<AuthService> authService, QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onLogoutOrSwitchUser();
    void onToggleMenu();
    void onNavChanged(int index);
    void onCategoryChanged(int index);
    void onChooseNewEquipmentImage();
    void onAddEquipment();
    void onRemoveEquipment();
    void onRentEquipment();
    void onReturnEquipment();
    void onClientsTableItemChanged(QTableWidgetItem* item);
    void onOpenClientHistory(const QString& clientName);
    void onSortByPrice();
    void onFilterChanged();
    void onResetFilters();
    void onCreateReport();
    void onEditTableItemChanged(QTableWidgetItem* item);
    void onEditTableCellClicked(int row, int column);
    void onShiftCalendarDays(int deltaDays);
    void onJumpCalendarToday();
    void onCalendarCellClicked(int row, int column);
    void onViewOrAddEquipmentImage(int equipmentId);
    void onCompareWithPreviousMonth();
    void onOpenOrderDetails(int equipmentId);
    void onCreatePdfReport();
    void onWeatherCityChanged(int index);
    void onWeatherModeChanged(int index);
    void onRefreshWeatherClicked();
    void onWeatherUpdated(const WeatherSnapshot& snapshot);
    void onWeatherError(const QString& errorMessage);

private:
    std::shared_ptr<AuthService> authService;
    QLabel* currentUserLabel = nullptr;
    QPushButton* logoutBtn = nullptr;
    QPushButton* createReportFinBtn = nullptr;
    QPushButton* addEquipmentBtn = nullptr;

    std::shared_ptr<RentalService> rentalService;
    bool sortAscending = true;
    bool isPopulatingEditTable = false;

    // Кнопка открытия/скрытия меню и боковая панель
    QPushButton* menuToggleBtn;
    QFrame* sideMenuFrame;
    QListWidget* navList;
    QStackedWidget* pagesStack;

    // --- Страница 0: Прокат и каталог ---
    QLineEdit* searchEdit;
    QComboBox* filterStatusCombo;
    QComboBox* filterCategoryCombo;
    QPushButton* sortPriceBtn;
    QTableWidget* tableWidget;
    QLabel* selectedInfoLabel;
    QPushButton* rentBtn;
    QPushButton* returnBtn;
    QPushButton* removeBtn;

    // --- Страница 1: Редактирование и добавление ---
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
    QString pendingNewImagePath;
    QLabel* newImageNameLabel;

    // --- Страница 2: Календарь аренды ---
    QDate calendarStartDate;
    int calendarDaysCount = 14;
    QComboBox* calCategoryCombo;
    QLineEdit* calSearchEdit;
    QLabel* calPeriodLabel;
    QTableWidget* calendarTable;

    // --- Страница 3: Финансы ---
    QLabel* finCompletedRevenueLabel;
    QLabel* finActiveRevenueLabel;
    QLabel* finActiveDepositsLabel;
    QLabel* finCompletedCountLabel;
    CategoryPieChartWidget* finPieChart;
    MonthlyRevenueChartWidget* finMonthlyChart;
    QTableWidget* finOperationsTable;

    QTextEdit* logTextEdit;
    QDoubleSpinBox* costPriceSpin = nullptr;
    QLabel* finTotalCostLabel = nullptr;
    QLabel* finNetProfitLabel = nullptr;
    QPushButton* createPdfReportBtn = nullptr;

    void applyRolePermissions();
    
    QTableWidget* clientsTable = nullptr;
    QLineEdit* clientSearchEdit = nullptr;
    QComboBox* clientActiveFilterCombo = nullptr;

    // --- Погода под кнопками проката ---
    WeatherService* weatherService = nullptr;
    QComboBox* weatherCityCombo = nullptr;
    QComboBox* weatherModeCombo = nullptr;
    QPushButton* refreshWeatherBtn = nullptr;
    QLabel* weatherSummaryLabel = nullptr;
    QLabel* weatherFactorLabel = nullptr;

    void setupClientsPage(QWidget* page);
    void refreshClientsTable();
    
    void setupUI();
    void setupRentalPage(QWidget* page);
    void setupEditPage(QWidget* page);
    void setupCalendarPage(QWidget* page);
    void setupFinancePage(QWidget* page);
    void setupLogPage(QWidget* page);
    void applyStylesheet();

    void refreshAllViews();
    void refreshRentalTable();
    void refreshEditTable();
    void refreshCalendarTable();
    void refreshFinanceView();
    void refreshLogs();

    void clearValidationError(QLineEdit* edit, QLabel* errorLabel);
    void showValidationError(QLineEdit* edit, QLabel* errorLabel, const QString& message);
    void updateSelectionActions();
    int getSelectedEquipmentId(QTableWidget* targetTable = nullptr) const;

    void showOrderDetailsDialog(int equipmentId, const std::vector<Rental>& rentals, const QDate& contextDate);
    void updateRemoveButtonState();
    QString getSelectedRenterName() const;

    QWidget* createRowImageButtonWidget(int equipmentId, bool hasImage);
    void openImageViewerDialog(int equipmentId, const QString& filePath);
    QString promptSelectImageFile(const QString& title);
};

#endif // MAINWINDOW_H