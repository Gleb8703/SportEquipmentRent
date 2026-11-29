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
#include <QTabWidget>
#include "RentalManager.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override = default;

private slots:
    void onCategoryChanged(int index);
    void onAddEquipment();
    void onRemoveEquipment();
    void onRentEquipment();
    void onReturnEquipment();
    void onShowClientHistory();
    void onSortByPrice();
    void onFilterChanged();
    void onResetFilters();
    void onSaveFile();
    void onLoadFile();

private:
    RentalManager manager;
    bool sortAscending = true;

    // Фильтры и верхняя панель
    QLineEdit* searchEdit;
    QComboBox* filterStatusCombo;
    QComboBox* filterCategoryCombo;
    QPushButton* sortPriceBtn;

    // Таблица инвентаря
    QTableWidget* tableWidget;

    // Правая панель (вкладки: добавление и операции)
    QTabWidget* rightTabs;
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

    QLabel* selectedInfoLabel;
    QPushButton* rentBtn;
    QPushButton* returnBtn;
    QPushButton* removeBtn;

    // Журнал событий
    QTextEdit* logTextEdit;

    void setupUI();
    void applyStylesheet();
    void populateInitialData();
    void refreshTable();
    void refreshLogs();
    void clearValidationError(QLineEdit* edit, QLabel* errorLabel);
    void showValidationError(QLineEdit* edit, QLabel* errorLabel, const QString& message);
    void updateSelectionActions();
    int getSelectedEquipmentId() const;
    QString getSelectedRenterName() const;
};

#endif // MAINWINDOW_H