#include "MainWindow.h"
#include "EquipmentRepository.h"
#include "RentalRepository.h"
#include "FileStateStorage.h"
#include "TextReportGenerator.h"
#include "FileLogWriter.h"
#include "WinterCategory.h"
#include "CyclingCategory.h"
#include "WaterCategory.h"
#include "Client.h"
#include "Tariff.h"
#include "SportEquipment.h"
#include "ReturnCalculation.h"
#include "Exceptions.h"
#include "LoginDialog.h"
#include "PdfReportGenerator.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QPixmap>
#include <QSplitter>
#include <QScrollArea>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QDateTime>
#include <QCoreApplication>
#include <QDir>
#include <algorithm>
#include <cmath>
#include <map>

namespace {
QString russianShortDayName(const QDate& date) {
    switch (date.dayOfWeek()) {
    case Qt::Monday:    return "пн";
    case Qt::Tuesday:   return "вт";
    case Qt::Wednesday: return "ср";
    case Qt::Thursday:  return "чт";
    case Qt::Friday:    return "пт";
    case Qt::Saturday:  return "сб";
    case Qt::Sunday:    return "вс";
    default:            return "";
    }
}

// Единая точка настройки цветов категорий для диаграмм.
// При добавлении новой категории можно задать ей цвет здесь (или сработает запасная палитра).
QColor colorForCategory(const QString& categoryName, int fallbackIndex = 0) {
    if (categoryName == "Зимний инвентарь") return QColor("#2563eb");
    if (categoryName == "Велоспорт")        return QColor("#16a34a");
    if (categoryName == "Водный инвентарь") return QColor("#0891b2");

    static const QColor palette[] = {
        QColor("#d97706"),
        QColor("#7c3aed"),
        QColor("#db2777"),
        QColor("#0d9488"),
        QColor("#4f46e5"),
        QColor("#65a30d")
    };
    constexpr int paletteSize = static_cast<int>(std::size(palette));
    return palette[std::abs(fallbackIndex) % paletteSize];
}

// Порядок месяцев на оси X: от декабря (индекс 0) до ноября (индекс 11).
int monthToDecToNovIndex(int month1To12) {
    if (month1To12 == 12) return 0;
    if (month1To12 >= 1 && month1To12 <= 11) return month1To12;
    return 0;
}

const QStringList& decToNovMonthLabels() {
    static const QStringList labels = {
        "Дек", "Янв", "Фев", "Мар", "Апр", "Май",
        "Июн", "Июл", "Авг", "Сен", "Окт", "Ноя"
    };
    return labels;
}
} // namespace

// --- Виджет круговой диаграммы выручки по категориям ---
class CategoryPieChartWidget : public QWidget {
public:
    struct Slice {
        QString category;
        double amount = 0.0;
        QColor color;
    };

    explicit CategoryPieChartWidget(QWidget* parent = nullptr)
        : QWidget(parent) {
        setMinimumHeight(250);
    }

    void setSlices(const std::vector<Slice>& newSlices) {
        slices = newSlices;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        p.fillRect(rect(), QColor("#ffffff"));

        double total = 0.0;
        for (const auto& s : slices) {
            if (s.amount > 0.0) total += s.amount;
        }

        const int pad = 16;
        const int legendWidth = 230;
        int availW = std::max(120, width() - pad * 3 - legendWidth);
        int availH = std::max(120, height() - pad * 2);
        int diameter = std::min(availW, availH);

        QRect pieRect(pad, height() / 2 - diameter / 2, diameter, diameter);

        if (total <= 0.0) {
            p.setPen(QColor("#cbd5e1"));
            p.setBrush(QColor("#f1f5f9"));
            p.drawEllipse(pieRect);

            p.setPen(QColor("#64748b"));
            p.drawText(pieRect, Qt::AlignCenter, "Нет завершённых\nвыручек");
        } else {
            double startAngleDeg = 90.0;
            for (const auto& s : slices) {
                if (s.amount <= 0.0) continue;
                double spanDeg = -(s.amount / total) * 360.0;
                p.setPen(QPen(QColor("#ffffff"), 2));
                p.setBrush(s.color);
                p.drawPie(pieRect, static_cast<int>(std::round(startAngleDeg * 16.0)),
                          static_cast<int>(std::round(spanDeg * 16.0)));
                startAngleDeg += spanDeg;
            }
        }

        // Легенда справа от круга
        int legendX = pieRect.right() + 20;
        int legendY = pad + 8;
        QFont titleFont = p.font();
        titleFont.setBold(true);
        p.setFont(titleFont);
        p.setPen(QColor("#0f172a"));
        p.drawText(legendX, legendY, "Выручка по категориям");
        legendY += 24;

        QFont itemFont = p.font();
        itemFont.setBold(false);
        p.setFont(itemFont);

        for (const auto& s : slices) {
            if (legendY + 24 > height() - pad) break;

            QRect swatch(legendX, legendY - 11, 14, 14);
            p.setPen(Qt::NoPen);
            p.setBrush(s.color);
            p.drawRoundedRect(swatch, 3, 3);

            double pct = (total > 0.0) ? (s.amount / total * 100.0) : 0.0;
            QString text = QString("%1 — %2 Br (%3%)")
                               .arg(s.category)
                               .arg(s.amount, 0, 'f', 2)
                               .arg(pct, 0, 'f', 1);

            p.setPen(QColor("#1e293b"));
            p.drawText(QRect(legendX + 22, legendY - 14, std::max(80, width() - legendX - 28), 20),
                       Qt::AlignLeft | Qt::AlignVCenter, text);
            legendY += 24;
        }
    }

private:
    std::vector<Slice> slices;
};

struct MonthRevenuePoint {
    QString label;
    double total = 0.0;
};
class MonthlyRevenueChartWidget : public QWidget {
public:
    explicit MonthlyRevenueChartWidget(QWidget* parent = nullptr)
        : QWidget(parent) {
        setMinimumHeight(280);
        setRollingWindow(QDate::currentDate(), {});
    }

    void setRollingWindow(const QDate& anchorDate,
                          const std::map<int, double>& totalsByYearMonth) {
        QDate base(anchorDate.year(), anchorDate.month(), 1);
        QDate start = base.addMonths(-11);

        static const char* kShortMonths[12] = {
            "Янв", "Фев", "Мар", "Апр", "Май", "Июн",
            "Июл", "Авг", "Сен", "Окт", "Ноя", "Дек"
        };

        pointsData.clear();
        pointsData.reserve(12);

        for (int i = 0; i < 12; ++i) {
            QDate m = start.addMonths(i);
            int ym = m.year() * 100 + m.month();
            auto it = totalsByYearMonth.find(ym);
            double sum = (it != totalsByYearMonth.end()) ? it->second : 0.0;

            QString label = QString("%1 %2")
                                .arg(kShortMonths[m.month() - 1])
                                .arg(m.year() % 100, 2, 10, QChar('0'));
            pointsData.push_back(MonthRevenuePoint{label, sum});
        }

        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor("#ffffff"));

        const int leftMargin = 72;
        const int rightMargin = 20;
        const int topMargin = 24;
        const int bottomMargin = 42;

        int plotW = std::max(100, width() - leftMargin - rightMargin);
        int plotH = std::max(100, height() - topMargin - bottomMargin);
        QRect plotRect(leftMargin, topMargin, plotW, plotH);

        double maxVal = 0.0;
        for (const auto& pt : pointsData) {
            if (pt.total > maxVal) maxVal = pt.total;
        }
        if (maxVal <= 0.0) maxVal = 100.0;
        maxVal *= 1.15;

        // Горизонтальные линии сетки и подписи оси Y
        const int gridSteps = 4;
        QFont smallFont = p.font();
        smallFont.setPointSize(10);
        p.setFont(smallFont);

        for (int i = 0; i <= gridSteps; ++i) {
            double frac = static_cast<double>(i) / gridSteps;
            int y = plotRect.bottom() - static_cast<int>(std::round(frac * plotH));
            double axisVal = maxVal * frac;

            p.setPen(QPen(i == 0 ? QColor("#94a3b8") : QColor("#e2e8f0"), 1));
            p.drawLine(plotRect.left(), y, plotRect.right(), y);

            p.setPen(QColor("#64748b"));
            p.drawText(QRect(4, y - 10, leftMargin - 10, 20),
                       Qt::AlignRight | Qt::AlignVCenter,
                       QString::number(axisVal, 'f', 0));
        }

        // Ось Y
        p.setPen(QPen(QColor("#94a3b8"), 1));
        p.drawLine(plotRect.left(), plotRect.top(), plotRect.left(), plotRect.bottom());

        const int count = static_cast<int>(pointsData.size());
        if (count == 0) return;

        double stepX = static_cast<double>(plotW) / count;

        QVector<QPointF> points;
        points.reserve(count);

        for (int i = 0; i < count; ++i) {
            double cx = plotRect.left() + (i + 0.5) * stepX;
            double frac = std::max(0.0, pointsData[i].total) / maxVal;
            double cy = plotRect.bottom() - frac * plotH;
            points.append(QPointF(cx, cy));

            // Подпись месяца и года по оси X
            p.setPen(QColor("#334155"));
            p.drawText(QRectF(plotRect.left() + i * stepX, plotRect.bottom() + 6, stepX, 24),
                       Qt::AlignCenter, pointsData[i].label);
        }

        // Заливка под линией и сама линия графика
        QPainterPath areaPath;
        areaPath.moveTo(points.first().x(), plotRect.bottom());
        for (const auto& pt : points) {
            areaPath.lineTo(pt);
        }
        areaPath.lineTo(points.last().x(), plotRect.bottom());
        areaPath.closeSubpath();

        p.setPen(Qt::NoPen);
        p.setBrush(QColor(37, 99, 235, 35));
        p.drawPath(areaPath);

        p.setPen(QPen(QColor("#2563eb"), 2.5));
        for (int i = 0; i + 1 < points.size(); ++i) {
            p.drawLine(points[i], points[i + 1]);
        }

        // Точки и подписи ненулевых значений
        for (int i = 0; i < points.size(); ++i) {
            p.setPen(QPen(QColor("#ffffff"), 1.5));
            p.setBrush(QColor("#2563eb"));
            p.drawEllipse(points[i], 4.5, 4.5);

            if (pointsData[i].total > 0.0) {
                p.setPen(QColor("#0f172a"));
                p.drawText(QRectF(points[i].x() - stepX * 0.6, points[i].y() - 20, stepX * 1.2, 16),
                           Qt::AlignCenter, QString::number(pointsData[i].total, 'f', 0));
            }
        }
    }

private:
    std::vector<MonthRevenuePoint> pointsData;
};

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent) {
    QDir appDir(QCoreApplication::applicationDirPath());
    std::string statePath = appDir.filePath("sportsEq_state.txt").toStdString();
    std::string logPath = appDir.filePath("sportsEq_log.txt").toStdString();

    auto eqRepo = std::make_shared<EquipmentRepository>();
    auto rRepo = std::make_shared<RentalRepository>();
    auto storage = std::make_shared<FileStateStorage>(statePath);
    auto reportGen = std::make_shared<TextReportGenerator>();
    auto logWriter = std::make_shared<FileLogWriter>(logPath);

    rentalService = std::make_shared<RentalService>(eqRepo, rRepo, storage, reportGen, logWriter);
    rentalService->initializeOrLoad();

    calendarStartDate = QDate::currentDate().addDays(-2);
    setupUI();
    weatherService = new WeatherService(this);
    connect(weatherService, &WeatherService::weatherUpdated, this, &MainWindow::onWeatherUpdated);
    connect(weatherService, &WeatherService::weatherError, this, &MainWindow::onWeatherError);
    weatherService->requestWeather();
    applyStylesheet();
    refreshAllViews();
    updateSelectionActions();
}

MainWindow::MainWindow(std::shared_ptr<AuthService> authSvc, QWidget *parent)
    : QMainWindow(parent), authService(std::move(authSvc)) {
    QDir appDir(QCoreApplication::applicationDirPath());
    std::string statePath = appDir.filePath("sportsEq_state.txt").toStdString();
    std::string logPath = appDir.filePath("sportsEq_log.txt").toStdString();

    auto eqRepo = std::make_shared<EquipmentRepository>();
    auto rRepo = std::make_shared<RentalRepository>();
    auto storage = std::make_shared<FileStateStorage>(statePath);
    auto reportGen = std::make_shared<TextReportGenerator>();
    auto logWriter = std::make_shared<FileLogWriter>(logPath);

    rentalService = std::make_shared<RentalService>(eqRepo, rRepo, storage, reportGen, logWriter);
    rentalService->initializeOrLoad();

    if (authService && authService->getCurrentUser()) {
        rentalService->recordSystemMessage("Вход в систему: " + authService->getCurrentUser()->getFormattedLabel());
    }

    calendarStartDate = QDate::currentDate().addDays(-2);
    setupUI();
    weatherService = new WeatherService(this);
    connect(weatherService, &WeatherService::weatherUpdated, this, &MainWindow::onWeatherUpdated);
    connect(weatherService, &WeatherService::weatherError, this, &MainWindow::onWeatherError);
    weatherService->requestWeather();
    applyStylesheet();
    applyRolePermissions();
    refreshAllViews();
    updateSelectionActions();
}

void MainWindow::closeEvent(QCloseEvent *event) {
    if (rentalService) {
        try {
            rentalService->saveState();
            rentalService->recordSystemMessage("Приложение закрыто.");
        } catch (...) {
            // Игнорируем ошибки при закрытии окна
        }
    }
    QMainWindow::closeEvent(event);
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

    currentUserLabel = new QLabel();
    currentUserLabel->setStyleSheet("color: #cbd5e1; font-size: 12px; font-weight: 600; background: transparent;");

    logoutBtn = new QPushButton("Сменить пользователя");
    logoutBtn->setObjectName("secondaryBtn");
    logoutBtn->setStyleSheet("padding: 4px 10px; font-size: 12px;");

    headerLay->addWidget(menuToggleBtn);
    headerLay->addWidget(appTitleLabel);
    headerLay->addStretch();
    headerLay->addWidget(currentUserLabel);
    headerLay->addWidget(logoutBtn);

    outerLayout->addWidget(topHeaderBar);

    QHBoxLayout* rootLayout = new QHBoxLayout();
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    sideMenuFrame = new QFrame();
    sideMenuFrame->setObjectName("sideMenuFrame");
    sideMenuFrame->setFixedWidth(250);

    QVBoxLayout* sideLayout = new QVBoxLayout(sideMenuFrame);
    sideLayout->setContentsMargins(10, 12, 10, 14);
    sideLayout->setSpacing(10);

    navList = new QListWidget();
    navList->setObjectName("navList");
    navList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    navList->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    navList->setFrameShape(QFrame::NoFrame);
    navList->setFocusPolicy(Qt::NoFocus);
    navList->addItem("Прокат");
    navList->addItem("Каталог");
    navList->addItem("Календарь аренды");
    navList->addItem("Финансы");
    navList->addItem("Клиенты");
    navList->addItem("Журнал событий");
    navList->setCurrentRow(0);
    navList->setFixedHeight(350);
    sideLayout->addWidget(navList);

    sideLayout->addStretch();

    rootLayout->addWidget(sideMenuFrame);

    pagesStack = new QStackedWidget();
    pagesStack->setContentsMargins(12, 12, 12, 12);

    QWidget* rentalPage = new QWidget();
    QWidget* editPage = new QWidget();
    QWidget* calendarPage = new QWidget();
    QWidget* financePage = new QWidget();
    QWidget* clientsPage = new QWidget();
    QWidget* logPage = new QWidget();

    setupRentalPage(rentalPage);
    setupEditPage(editPage);
    setupCalendarPage(calendarPage);
    setupFinancePage(financePage);
    setupClientsPage(clientsPage);
    setupLogPage(logPage);

    pagesStack->addWidget(rentalPage);
    pagesStack->addWidget(editPage);
    pagesStack->addWidget(calendarPage);
    pagesStack->addWidget(financePage);
    pagesStack->addWidget(clientsPage);
    pagesStack->addWidget(logPage);

    rootLayout->addWidget(pagesStack, 1);
    outerLayout->addLayout(rootLayout, 1);

    connect(menuToggleBtn, &QPushButton::clicked, this, &MainWindow::onToggleMenu);
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::onLogoutOrSwitchUser);
    connect(navList, &QListWidget::currentRowChanged, this, &MainWindow::onNavChanged);
}

void MainWindow::onToggleMenu() {
    sideMenuFrame->setVisible(!sideMenuFrame->isVisible());
}


void MainWindow::refreshFinanceView() {
    if (!rentalService) return;

    const auto& items = rentalService->getAllEquipment();
    const auto& rentals = rentalService->getAllRentals();

    std::map<int, QString> equipmentCategoryById;
    QStringList orderedCategories;

    auto registerCategory = [&orderedCategories](const QString& cat) {
        if (!cat.isEmpty() && !orderedCategories.contains(cat)) {
            orderedCategories.append(cat);
        }
    };

    for (const auto& item : items) {
        if (!item) continue;
        QString cat = QString::fromStdString(item->getCategoryName());
        equipmentCategoryById[item->getId()] = cat;
        registerCategory(cat);
    }

    double completedRevenue = 0.0;
    double activeRevenue = 0.0;
    int completedCount = 0;

    std::map<QString, double> revenueByCategory;
    for (const QString& cat : orderedCategories) {
        revenueByCategory[cat] = 0.0;
    }

    const QDate today = QDate::currentDate();
    const QDate windowStart = QDate(today.year(), today.month(), 1).addMonths(-11);
    const QDate windowEnd = QDate(today.year(), today.month(), today.daysInMonth());

    std::map<int, double> revenueByYearMonth;

    finOperationsTable->setRowCount(static_cast<int>(rentals.size()));

    for (size_t i = 0; i < rentals.size(); ++i) {
        const Rental& r = rentals[i];
        int row = static_cast<int>(i);

        QString catName = "Прочее";
        auto itCat = equipmentCategoryById.find(r.getEquipmentId());
        if (itCat != equipmentCategoryById.end() && !itCat->second.isEmpty()) {
            catName = itCat->second;
        }
        registerCategory(catName);

        double amount = r.getTotalCost();
        if (r.isCompleted()) {
            completedRevenue += amount;
            ++completedCount;
            revenueByCategory[catName] += amount;

            std::time_t ts = (r.getEndTimestamp() > 0) ? r.getEndTimestamp() : r.getStartTimestamp();
            if (ts > 0) {
                QDate dt = QDateTime::fromSecsSinceEpoch(static_cast<qint64>(ts)).date();
                if (dt >= windowStart && dt <= windowEnd) {
                    int ym = dt.year() * 100 + dt.month();
                    revenueByYearMonth[ym] += amount;
                }
            }
        } else {
            activeRevenue += amount;
        }

        QDateTime startDt = QDateTime::fromSecsSinceEpoch(static_cast<qint64>(r.getStartTimestamp()));
        QString dateStr = (r.getStartTimestamp() > 0) ? startDt.toString("dd.MM.yyyy") : "—";

        finOperationsTable->setItem(row, 0, new QTableWidgetItem(dateStr));
        finOperationsTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(r.getEquipmentTitle())));
        finOperationsTable->setItem(row, 2, new QTableWidgetItem(catName));
        finOperationsTable->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(r.getClient().getFullName())));

        QTableWidgetItem* stItem = new QTableWidgetItem(r.isCompleted() ? "Завершён" : "В прокате");
        stItem->setForeground(r.isCompleted() ? QColor("#15803d") : QColor("#d97706"));
        finOperationsTable->setItem(row, 4, stItem);

        finOperationsTable->setItem(row, 5, new QTableWidgetItem(QString::number(r.getTariff().getDeposit(), 'f', 2)));
        finOperationsTable->setItem(row, 6, new QTableWidgetItem(QString::number(amount, 'f', 2)));
    }

    double activeDeposits = 0.0;
    for (const auto& item : items) {
        if (item && item->isRented()) {
            activeDeposits += item->getDeposit();
        }
    }

    finCompletedRevenueLabel->setText(QString("%1 Br").arg(completedRevenue, 0, 'f', 2));
    finActiveRevenueLabel->setText(QString("%1 Br").arg(activeRevenue, 0, 'f', 2));
    finActiveDepositsLabel->setText(QString("%1 Br").arg(activeDeposits, 0, 'f', 2));
    finCompletedCountLabel->setText(QString::number(completedCount));

    std::vector<CategoryPieChartWidget::Slice> slices;
    slices.reserve(static_cast<size_t>(orderedCategories.size()));
    for (int idx = 0; idx < orderedCategories.size(); ++idx) {
        const QString& cat = orderedCategories[idx];
        slices.push_back(CategoryPieChartWidget::Slice{
            cat,
            revenueByCategory[cat],
            colorForCategory(cat, idx)
        });
    }
    finPieChart->setSlices(slices);
    finMonthlyChart->setRollingWindow(today, revenueByYearMonth);

    double totalCostPrice = 0.0;
    for (const auto& item : items) {
        if (item) {
            totalCostPrice += item->getCostPrice();
        }
    }
    double netProfit = completedRevenue - totalCostPrice;

    if (finTotalCostLabel) {
        finTotalCostLabel->setText(QString("%1 Br").arg(totalCostPrice, 0, 'f', 2));
    }
    if (finNetProfitLabel) {
        finNetProfitLabel->setText(QString("%1 Br").arg(netProfit, 0, 'f', 2));
        finNetProfitLabel->setStyleSheet(
            netProfit >= 0.0
                ? "font-size: 18px; font-weight: 700; color: #15803d;"
                : "font-size: 18px; font-weight: 700; color: #dc2626;"
        );
    }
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

    topBar->addWidget(new QLabel("Поиск:"));
    topBar->addWidget(searchEdit, 2);
    topBar->addWidget(new QLabel("Статус:"));
    topBar->addWidget(filterStatusCombo, 1);
    topBar->addWidget(new QLabel("Категория:"));
    topBar->addWidget(filterCategoryCombo, 1);
    topBar->addWidget(resetFilterBtn);
    topBar->addWidget(sortPriceBtn);

    mainLayout->addWidget(topPanel);

    QSplitter* splitter = new QSplitter(Qt::Horizontal);
    splitter->setHandleWidth(8);

    QGroupBox* tableGroup = new QGroupBox("Каталог инвентаря");
    QVBoxLayout* tableLayout = new QVBoxLayout(tableGroup);
    tableLayout->setContentsMargins(10, 12, 10, 10);

    tableWidget = new QTableWidget(0, 11);
    tableWidget->setHorizontalHeaderLabels({
        "ID", "Категория", "Производитель", "Наименование", "Тариф (Br/ч)", "Залог (Br)",
        "Характеристики", "Статус", "Арендатор", "Выдан", "Фото"
    });
    tableWidget->setAlternatingRowColors(true);
    tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tableWidget->setSortingEnabled(false);
    tableWidget->verticalHeader()->setVisible(false);
    tableWidget->verticalHeader()->setDefaultSectionSize(34);

    auto* header = tableWidget->horizontalHeader();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(QHeaderView::Interactive);

    tableWidget->setColumnWidth(0, 44);   // ID
    tableWidget->setColumnWidth(1, 130);  // Категория
    tableWidget->setColumnWidth(2, 110);  // Производитель
    header->setSectionResizeMode(3, QHeaderView::Stretch); // Наименование (тянется)
    tableWidget->setColumnWidth(4, 90);   // Тариф (Br/ч)
    tableWidget->setColumnWidth(5, 80);   // Залог (Br)
    header->setSectionResizeMode(6, QHeaderView::Stretch); // Характеристики (тянется)
    tableWidget->setColumnWidth(7, 92);   // Статус ("Свободен" / "В прокате")
    tableWidget->setColumnWidth(8, 170);  // Арендатор
    tableWidget->setColumnWidth(9, 128);  // Выдан (дата и время)
    tableWidget->setColumnWidth(10, 120); // Фото ("Добавить фото" целиком)

    header->setSectionResizeMode(0, QHeaderView::Fixed);
    header->setSectionResizeMode(7, QHeaderView::Fixed);
    header->setSectionResizeMode(10, QHeaderView::Fixed);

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
    opsLayout->addWidget(actionsBox);

    QGroupBox* weatherBox = new QGroupBox("Погода и ценовой фактор");
    QVBoxLayout* weatherLay = new QVBoxLayout(weatherBox);
    weatherLay->setSpacing(6);

    weatherCityCombo = new QComboBox();
    for (const auto& city : WeatherService::presetCities()) {
        weatherCityCombo->addItem(city.name);
    }

    weatherModeCombo = new QComboBox();
    weatherModeCombo->addItem(WeatherService::modeDisplayName(WeatherMode::LiveApi), static_cast<int>(WeatherMode::LiveApi));
    weatherModeCombo->addItem(WeatherService::modeDisplayName(WeatherMode::DemoSnowfall), static_cast<int>(WeatherMode::DemoSnowfall));
    weatherModeCombo->addItem(WeatherService::modeDisplayName(WeatherMode::DemoPrecipitation), static_cast<int>(WeatherMode::DemoPrecipitation));
    weatherModeCombo->addItem(WeatherService::modeDisplayName(WeatherMode::DemoSunnyHot), static_cast<int>(WeatherMode::DemoSunnyHot));
    weatherModeCombo->addItem(WeatherService::modeDisplayName(WeatherMode::DemoNormal), static_cast<int>(WeatherMode::DemoNormal));

    refreshWeatherBtn = new QPushButton("Обновить погоду");
    refreshWeatherBtn->setObjectName("secondaryBtn");

    weatherSummaryLabel = new QLabel("Минск: загрузка...");
    weatherSummaryLabel->setWordWrap(true);

    weatherFactorLabel = new QLabel("Выберите позицию для просмотра фактора");
    weatherFactorLabel->setWordWrap(true);
    weatherFactorLabel->setStyleSheet("font-weight: 600; color: #2563eb;");

    weatherLay->addWidget(new QLabel("Город:"));
    weatherLay->addWidget(weatherCityCombo);
    weatherLay->addWidget(new QLabel("Режим / сценарий:"));
    weatherLay->addWidget(weatherModeCombo);
    weatherLay->addWidget(weatherSummaryLabel);
    weatherLay->addWidget(weatherFactorLabel);
    weatherLay->addWidget(refreshWeatherBtn);

    opsLayout->addWidget(weatherBox);
    opsLayout->addStretch();
    splitter->addWidget(opsPanel);
    splitter->setStretchFactor(0, 4);
    splitter->setStretchFactor(1, 1);

    mainLayout->addWidget(splitter, 1);

    connect(rentBtn, &QPushButton::clicked, this, &MainWindow::onRentEquipment);
    connect(returnBtn, &QPushButton::clicked, this, &MainWindow::onReturnEquipment);
    connect(sortPriceBtn, &QPushButton::clicked, this, &MainWindow::onSortByPrice);
    connect(searchEdit, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(filterStatusCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFilterChanged);
    connect(filterCategoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onFilterChanged);
    connect(resetFilterBtn, &QPushButton::clicked, this, &MainWindow::onResetFilters);
    connect(tableWidget, &QTableWidget::itemSelectionChanged, this, &MainWindow::updateSelectionActions);

    connect(weatherCityCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onWeatherCityChanged);
    connect(weatherModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onWeatherModeChanged);
    connect(refreshWeatherBtn, &QPushButton::clicked,
            this, &MainWindow::onRefreshWeatherClicked);
}

void MainWindow::setupLogPage(QWidget* page) {
    QVBoxLayout* mainLay = new QVBoxLayout(page);
    mainLay->setContentsMargins(0, 0, 0, 0);
    mainLay->setSpacing(10);

    QFrame* topBar = new QFrame();
    topBar->setObjectName("topPanel");
    QHBoxLayout* topLay = new QHBoxLayout(topBar);
    topLay->setContentsMargins(12, 10, 12, 10);
    topLay->setSpacing(10);

    QLabel* titleLbl = new QLabel("Журнал событий");
    titleLbl->setStyleSheet("font-size: 16px; font-weight: 700; color: #0f172a;");

    QPushButton* refreshBtn = new QPushButton("Обновить");
    refreshBtn->setObjectName("secondaryBtn");

    QPushButton* exportReportBtn = new QPushButton("Сохранить в отчёт");
    exportReportBtn->setObjectName("primaryBtn");

    topLay->addWidget(titleLbl);
    topLay->addStretch();
    topLay->addWidget(refreshBtn);
    topLay->addWidget(exportReportBtn);

    mainLay->addWidget(topBar);

    QGroupBox* logGroup = new QGroupBox("История операций");
    QVBoxLayout* logLay = new QVBoxLayout(logGroup);
    logLay->setContentsMargins(10, 12, 10, 10);

    logTextEdit = new QTextEdit();
    logTextEdit->setReadOnly(true);
    logTextEdit->setStyleSheet("font-family: Consolas, 'Courier New', monospace; font-size: 13px;");

    logLay->addWidget(logTextEdit);
    mainLay->addWidget(logGroup, 1);

    connect(refreshBtn, &QPushButton::clicked, this, &MainWindow::refreshLogs);
    connect(exportReportBtn, &QPushButton::clicked, this, &MainWindow::onCreateReport);
}

void MainWindow::setupEditPage(QWidget* page) {
    QVBoxLayout* mainLayout = new QVBoxLayout(page);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(12);

    QSplitter* splitter = new QSplitter(Qt::Horizontal);
    splitter->setHandleWidth(8);

    QGroupBox* editTableGroup = new QGroupBox("Редактирование позиций (нажмите на ячейку для правки)");
    QVBoxLayout* tableLay = new QVBoxLayout(editTableGroup);
    tableLay->setContentsMargins(10, 12, 10, 10);
    tableLay->setSpacing(6);

    editTableWidget = new QTableWidget(0, 8);
    editTableWidget->setHorizontalHeaderLabels({
        "ID", "Категория", "Производитель", "Наименование", "Тариф (Br/ч)", "Залог (Br)", "Характеристики", "Фото"
    });
    editTableWidget->setAlternatingRowColors(true);
    editTableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    editTableWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    editTableWidget->setEditTriggers(QAbstractItemView::CurrentChanged | QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);
    editTableWidget->verticalHeader()->setVisible(false);
    editTableWidget->verticalHeader()->setDefaultSectionSize(36);

    auto* header = editTableWidget->horizontalHeader();
header->setStretchLastSection(false);
header->setSectionResizeMode(QHeaderView::Interactive);

header->setSectionResizeMode(0, QHeaderView::Fixed);       // ID
editTableWidget->setColumnWidth(0, 44);

editTableWidget->setColumnWidth(1, 125); // Категория
editTableWidget->setColumnWidth(2, 110); // Производитель

header->setSectionResizeMode(3, QHeaderView::Stretch);     // Наименование (тянется)

editTableWidget->setColumnWidth(4, 90);  // Тариф (Br/ч)
editTableWidget->setColumnWidth(5, 80);  // Залог (Br)

header->setSectionResizeMode(6, QHeaderView::Interactive); // Характеристики
editTableWidget->setColumnWidth(6, 230);

header->setSectionResizeMode(7, QHeaderView::Fixed);       // Фото
editTableWidget->setColumnWidth(7, 132);



    editHintLabel = new QLabel("Совет: нажмите на ячейку любой позиции, чтобы изменить значение. Новые позиции добавляются через форму справа.");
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
    rateSpin->setRange(1.0, 50000.0);
    rateSpin->setDecimals(2);
    rateSpin->setValue(15.0);
    rateSpin->setSuffix(" Br/ч");
    rateSpin->setFixedWidth(170);

    costPriceSpin = new QDoubleSpinBox();
    costPriceSpin->setRange(0.0, 500000.0);
    costPriceSpin->setDecimals(2);
    costPriceSpin->setValue(0.0);
    costPriceSpin->setSuffix(" Br");
    costPriceSpin->setFixedWidth(170);

    removeBtn = new QPushButton("Списать инвентарь");
    removeBtn->setObjectName("dangerBtn");
    removeBtn->setMinimumHeight(36);

    depositSpin = new QDoubleSpinBox();
    depositSpin->setRange(0.0, 200000.0);
    depositSpin->setDecimals(2);
    depositSpin->setValue(100.0);
    depositSpin->setSuffix(" Br");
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

    QWidget* imagePickerBox = new QWidget();
    QHBoxLayout* imgLay = new QHBoxLayout(imagePickerBox);
    imgLay->setContentsMargins(0, 0, 0, 0);
    imgLay->setSpacing(6);

    QPushButton* pickImgBtn = new QPushButton("Выбрать фото");
    pickImgBtn->setObjectName("secondaryBtn");

    newImageNameLabel = new QLabel("Не выбрано");
    newImageNameLabel->setObjectName("mutedLabel");
    newImageNameLabel->setWordWrap(true);

    imgLay->addWidget(pickImgBtn);
    imgLay->addWidget(newImageNameLabel, 1);

    QPushButton* addBtn = new QPushButton("Добавить в каталог");
    addBtn->setObjectName("successBtn");

    formLayout->addRow("Категория:", categoryCombo);
    formLayout->addRow("Производитель:", manufacturerContainer);
    formLayout->addRow("Название:", nameContainer);
    formLayout->addRow("Тариф:", rateSpin);
    formLayout->addRow("Залог:", depositSpin);
    formLayout->addRow("Себестоимость:", costPriceSpin);
    formLayout->addRow("Параметр:", specificStack);
    formLayout->addRow("Изображение:", imagePickerBox);
    formLayout->addRow(addBtn);

    addSideLay->addWidget(addGroup);
    addSideLay->addWidget(removeBtn);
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
    connect(pickImgBtn, &QPushButton::clicked, this, &MainWindow::onChooseNewEquipmentImage);
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddEquipment);
    connect(removeBtn, &QPushButton::clicked, this, &MainWindow::onRemoveEquipment);
    connect(editTableWidget, &QTableWidget::itemSelectionChanged, this, &MainWindow::updateRemoveButtonState);

    connect(editTableWidget, &QTableWidget::itemChanged, this, &MainWindow::onEditTableItemChanged);
    connect(editTableWidget, &QTableWidget::cellClicked, this, &MainWindow::onEditTableCellClicked);
}
void MainWindow::updateRemoveButtonState() {
    if (!removeBtn) return;

    bool canRemove = authService && authService->hasPermission(Permission::RemoveEquipment);
    int id = (editTableWidget && rentalService) ? getSelectedEquipmentId(editTableWidget) : -1;
    auto item = (id > 0) ? rentalService->findEquipment(id) : nullptr;

    removeBtn->setEnabled(canRemove && item && item->canBeRemoved());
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
    calendarTable->setFocusPolicy(Qt::NoFocus);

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
    connect(calendarTable, &QTableWidget::cellClicked, this, &MainWindow::onCalendarCellClicked);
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
            padding: 9px 12px;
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
            background: transparent;
            alternate-background-color: #f8fafc;
            border: 1px solid #e2e8f0;
            border-radius: 6px;
            gridline-color: #e2e8f0;
        }
        QTableWidget::item:selected,
        QTableWidget::item:focus {
            background-color: #dbeafe;
            color: #0f172a;
            outline: none;
            border: none;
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

void MainWindow::onNavChanged(int index) {
    pagesStack->setCurrentIndex(index);
    if (index == 0) {
        refreshRentalTable();
        updateSelectionActions();
    } else if (index == 1) {
        refreshEditTable();
    } else if (index == 2) {
        refreshCalendarTable();
    } else if (index == 3) {
        refreshFinanceView();
    } else if (index == 4) {
        refreshClientsTable();
    } else if (index == 5) {
        refreshLogs();
    }
}

void MainWindow::refreshAllViews() {
    refreshRentalTable();
    refreshEditTable();
    refreshCalendarTable();
    refreshFinanceView();
    refreshClientsTable();
    refreshLogs();
}

void MainWindow::refreshRentalTable() {
    int selectedId = getSelectedEquipmentId(tableWidget);
    tableWidget->setRowCount(0);

    QString query = searchEdit->text().trimmed().toLower();
    int statusIdx = filterStatusCombo->currentIndex();
    QString selectedCategory = filterCategoryCombo->currentText();
    bool filterByCategory = (filterCategoryCombo->currentIndex() > 0);

    const auto& items = rentalService->getAllEquipment();
    int rowToSelect = -1;

    for (const auto& item : items) {
        if (!item) continue;
        if (statusIdx == 1 && item->isRented()) continue;
        if (statusIdx == 2 && !item->isRented()) continue;

        QString category = QString::fromStdString(item->getCategoryName());
        if (filterByCategory && category != selectedCategory) continue;

        QString manufacturer = QString::fromStdString(item->getManufacturer());
        QString name = QString::fromStdString(item->getName());
        QString renter = item->isRented() ? QString::fromStdString(item->getCurrentClient().getFullName()) : "";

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
                double baseRate = item->getHourlyRate();
        PriceFactorInfo factorInfo = weatherService
            ? weatherService->factorForCategory(category)
            : PriceFactorInfo{};
        double mult = factorInfo.multiplier;
        double adjRate = baseRate * mult;
        QString rateText = (std::abs(mult - 1.0) > 1e-6)
            ? QString("%1 (%2)").arg(adjRate, 0, 'f', 2).arg(factorInfo.badgeText)
            : QString::number(baseRate, 'f', 2);

        tableWidget->setItem(row, 4, new QTableWidgetItem(rateText));        tableWidget->setItem(row, 5, new QTableWidgetItem(QString::number(item->getDeposit(), 'f', 2)));
        tableWidget->setItem(row, 6, new QTableWidgetItem(QString::fromStdString(item->getSpecsDescription())));

        QTableWidgetItem* statusItem = new QTableWidgetItem(QString::fromStdString(item->getStatusLabel()));
        statusItem->setForeground(item->isRented() ? QColor("#dc2626") : QColor("#15803d"));
        QFont font = statusItem->font();
        font.setBold(true);
        statusItem->setFont(font);
        tableWidget->setItem(row, 7, statusItem);

        tableWidget->setItem(row, 8, new QTableWidgetItem(renter));
        tableWidget->setItem(row, 9, new QTableWidgetItem(QString::fromStdString(item->getFormattedRentStart())));
        tableWidget->setCellWidget(row, 10, createRowImageButtonWidget(item->getId(), item->hasImage()));

        bool hasOrder = item->isRented();
        if (!hasOrder) {
            for (const auto& r : rentalService->getAllRentals()) {
                if (r.getEquipmentId() == item->getId() && !r.isCompleted()) {
                    hasOrder = true;
                    break;
                }
            }
        }

        if (hasOrder) {
            QWidget* orderWrap = new QWidget();
            QHBoxLayout* orderLay = new QHBoxLayout(orderWrap);
            orderLay->setContentsMargins(4, 2, 4, 2);
            orderLay->setAlignment(Qt::AlignCenter);

            QPushButton* orderBtn = new QPushButton("Заказ");
            orderBtn->setObjectName("primaryBtn");
            orderBtn->setStyleSheet("padding: 3px 10px; font-size: 12px;");
            int eqId = item->getId();
            connect(orderBtn, &QPushButton::clicked, this, [this, eqId]() {
                onOpenOrderDetails(eqId);
            });

            orderLay->addWidget(orderBtn);
            tableWidget->setCellWidget(row, 11, orderWrap);
        } else {
            QTableWidgetItem* noOrderItem = new QTableWidgetItem("—");
            noOrderItem->setTextAlignment(Qt::AlignCenter);
            noOrderItem->setForeground(QColor("#94a3b8"));
            tableWidget->setItem(row, 11, noOrderItem);
        }
    }

    if (rowToSelect >= 0) {
        tableWidget->selectRow(rowToSelect);
    }
    updateSelectionActions();
}

void MainWindow::refreshEditTable() {
    isPopulatingEditTable = true;
    editTableWidget->setRowCount(0);

    const auto& items = rentalService->getAllEquipment();
    for (const auto& item : items) {
        if (!item) continue;
        int row = editTableWidget->rowCount();
        editTableWidget->insertRow(row);

        QTableWidgetItem* idItem = new QTableWidgetItem(QString::number(item->getId()));
        idItem->setFlags(idItem->flags() & ~Qt::ItemIsEditable);
        idItem->setBackground(QColor("#f8fafc"));

        QTableWidgetItem* catItem = new QTableWidgetItem(QString::fromStdString(item->getCategoryName()));
        catItem->setFlags(catItem->flags() & ~Qt::ItemIsEditable);
        catItem->setBackground(QColor("#f8fafc"));

        editTableWidget->setItem(row, 0, idItem);
        editTableWidget->setItem(row, 1, catItem);
        editTableWidget->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(item->getManufacturer())));
        editTableWidget->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(item->getName())));
        editTableWidget->setItem(row, 4, new QTableWidgetItem(QString::number(item->getHourlyRate(), 'f', 2)));
        editTableWidget->setItem(row, 5, new QTableWidgetItem(QString::number(item->getDeposit(), 'f', 2)));
        editTableWidget->setItem(row, 6, new QTableWidgetItem(QString::fromStdString(item->getSpecsDescription())));
        editTableWidget->setCellWidget(row, 7, createRowImageButtonWidget(item->getId(), item->hasImage()));
    }

    isPopulatingEditTable = false;
}

void MainWindow::refreshCalendarTable() {
    calendarTable->clearSpans();
    calendarTable->setColumnCount(1 + calendarDaysCount);
    QStringList headers;
    headers << "Инвентарь";

    QDate today = QDate::currentDate();
    for (int d = 0; d < calendarDaysCount; ++d) {
        QDate dt = calendarStartDate.addDays(d);
        headers << (dt.toString("dd.MM") + "\n" + russianShortDayName(dt));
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

    const auto& items = rentalService->getAllEquipment();
    const auto& records = rentalService->getAllRentals();

    std::vector<std::shared_ptr<SportEquipment>> filteredItems;
    for (const auto& item : items) {
        if (!item) continue;
        QString cat = QString::fromStdString(item->getCategoryName());
        if (filterByCat && cat != selectedCat) continue;

        QString title = QString::fromStdString(item->getFullTitle());
        bool matchesItem = query.isEmpty() ||
                           title.toLower().contains(query) ||
                           cat.toLower().contains(query);

        bool matchesClient = false;
        if (!query.isEmpty()) {
            for (const auto& rec : records) {
                if (rec.getEquipmentId() == item->getId() &&
                    QString::fromStdString(rec.getClient().getFullName()).toLower().contains(query)) {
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
            QString("#%1  %2").arg(item->getId()).arg(QString::fromStdString(item->getFullTitle()))
        );
        equipCell->setData(Qt::UserRole, item->getId());
        equipCell->setToolTip(
            QString("%1 • %2 • %3 Br/ч")
                .arg(QString::fromStdString(item->getCategoryName()))
                .arg(QString::fromStdString(item->getSpecsDescription()))
                .arg(item->getHourlyRate(), 0, 'f', 0)
        );
        QFont eFont = equipCell->font();
        eFont.setBold(true);
        equipCell->setFont(eFont);
        calendarTable->setItem(row, 0, equipCell);

        struct DayMatch {
            const Rental* rental;
            QString signature;
            QString label;
            QString tooltip;
        };

        std::vector<std::vector<DayMatch>> dayMatches(calendarDaysCount);

        for (int d = 0; d < calendarDaysCount; ++d) {
            QDate dayDate = calendarStartDate.addDays(d);
            QDateTime dayStart(dayDate, QTime(0, 0, 0));
            QDateTime dayEnd = dayStart.addDays(1);
            qint64 dayStartSec = dayStart.toSecsSinceEpoch();
            qint64 dayEndSec = dayEnd.toSecsSinceEpoch();

            for (const auto& rec : records) {
                if (rec.getEquipmentId() != item->getId() || rec.getStartTimestamp() == 0) continue;
                qint64 recStart = static_cast<qint64>(rec.getStartTimestamp());
                qint64 recEnd = static_cast<qint64>(rec.getEndTimestamp() > 0
                    ? rec.getEndTimestamp()
                    : (rec.getStartTimestamp() + static_cast<std::time_t>(rec.getHours()) * 3600));
                if (recEnd <= recStart) recEnd = recStart + 3600;

                if (recStart < dayEndSec && recEnd > dayStartSec) {
                    QString cName = QString::fromStdString(rec.getClient().getFullName());
                    QString startHM = QDateTime::fromSecsSinceEpoch(recStart).toString("HH:mm");
                    QString endHM = rec.isCompleted()
                        ? QDateTime::fromSecsSinceEpoch(recEnd).toString("HH:mm")
                        : "в прокате";

                    QString sig = QString("%1|%2|%3|%4")
                                      .arg(rec.getEquipmentId())
                                      .arg(cName)
                                      .arg(static_cast<qint64>(rec.getStartTimestamp()))
                                      .arg(rec.isCompleted() ? 1 : 0);

                    QString lbl = QString("%1 (%2–%3)").arg(cName, startHM, endHM);
                    QString tip = QString("Клиент: %1\nТел.: %2 | Email: %3\nС %4 по %5 (%6 ч., %7 Br)")
                                      .arg(cName)
                                      .arg(QString::fromStdString(rec.getClient().getPhone()))
                                      .arg(QString::fromStdString(rec.getClient().getEmail()))
                                      .arg(QString::fromStdString(rec.getFormattedStart()))
                                      .arg(QString::fromStdString(rec.getFormattedEnd()))
                                      .arg(rec.getHours())
                                      .arg(rec.getTotalCost(), 0, 'f', 0);

                    dayMatches[d].push_back(DayMatch{&rec, sig, lbl, tip});
                }
            }
        }

        for (int d = 0; d < calendarDaysCount; ++d) {
            QDate dayDate = calendarStartDate.addDays(d);
            bool isWeekend = (dayDate.dayOfWeek() == Qt::Saturday || dayDate.dayOfWeek() == Qt::Sunday);
            bool isToday = (dayDate == today);
            QColor baseBg = isToday ? QColor("#eff6ff") : (isWeekend ? QColor("#f1f5f9") : QColor("#ffffff"));

            QTableWidgetItem* cell = new QTableWidgetItem("");
            cell->setBackground(baseBg);
            calendarTable->setItem(row, 1 + d, cell);
        }

        int d = 0;
        while (d < calendarDaysCount) {
            if (dayMatches[d].empty()) {
                ++d;
                continue;
            }

            QStringList groupSigs;
            for (const auto& m : dayMatches[d]) groupSigs << m.signature;
            QString daySig = groupSigs.join("||");

            auto matchesSpan = [&](int dayIndex) -> bool {
    const auto& matches = dayMatches[dayIndex];
    if (matches.empty()) return false;

    QStringList sigs;
    sigs.reserve(static_cast<qsizetype>(matches.size()));
    for (const auto& m : matches) sigs << m.signature;
    return sigs.join("||") == daySig;
};

int spanLen = 1;
while ((d + spanLen < calendarDaysCount) && matchesSpan(d + spanLen)) {
    ++spanLen;
}


            QStringList labels;
            QStringList tips;
            bool hasActive = false;
            for (const auto& m : dayMatches[d]) {
                labels << m.label;
                tips << m.tooltip;
                if (m.rental && !m.rental->isCompleted()) {
                    hasActive = true;
                }
            }

            QTableWidgetItem* spanCell = calendarTable->item(row, 1 + d);
            spanCell->setText(labels.join("\n"));
            spanCell->setToolTip(tips.join("\n\n"));
            spanCell->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            if (hasActive) {
                spanCell->setBackground(QColor("#16a34a"));
                spanCell->setForeground(QColor("#ffffff"));
            } else {
                spanCell->setBackground(QColor("#2563eb"));
                spanCell->setForeground(QColor("#ffffff"));
            }
            QFont bFont = spanCell->font();
            bFont.setBold(true);
            bFont.setPointSize(11);
            spanCell->setFont(bFont);

            if (spanLen > 1) {
                calendarTable->setSpan(row, 1 + d, 1, spanLen);
            }

            d += spanLen;
        }
    }
}

void MainWindow::refreshLogs() {
    logTextEdit->clear();
    const auto& records = rentalService->getLogger().getEntries();
    for (const auto& rec : records) {
        logTextEdit->append(QString("[%1] %2")
                                .arg(QString::fromStdString(rec.first))
                                .arg(QString::fromStdString(rec.second)));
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
    auto item = (id > 0) ? rentalService->findEquipment(id) : nullptr;

    if (!item) {
        selectedInfoLabel->setText("Выберите строку в таблице, чтобы выполнить действие.");
        rentBtn->setEnabled(false);
        returnBtn->setEnabled(false);
        removeBtn->setEnabled(false);
        return;
    }

    bool rented = item->isRented();
    const Client& cl = item->getCurrentClient();
    QString statusHtml = rented
        ? QString("В прокате у <b>%1</b><br>Тел.: %2<br>Email: %3")
              .arg(QString::fromStdString(cl.getFullName()).toHtmlEscaped())
              .arg(QString::fromStdString(cl.getPhone()).toHtmlEscaped())
              .arg(QString::fromStdString(cl.getEmail()).toHtmlEscaped())
        : "Свободен";

    selectedInfoLabel->setText(
        QString("<b>%1</b> (ID #%2)<br>"
                "Категория: %3<br>"
                "Тариф: %4 Br/ч • Залог: %5 Br<br>"
                "Статус: %6")
            .arg(QString::fromStdString(item->getFullTitle()).toHtmlEscaped())
            .arg(item->getId())
            .arg(QString::fromStdString(item->getCategoryName()).toHtmlEscaped())
            .arg(item->getHourlyRate(), 0, 'f', 2)
            .arg(item->getDeposit(), 0, 'f', 2)
            .arg(statusHtml)
    );

    bool canRentReturn = authService && authService->hasPermission(Permission::RentAndReturn);
    bool canRemove     = authService && authService->hasPermission(Permission::RemoveEquipment);

    rentBtn->setEnabled(canRentReturn && !rented);
    returnBtn->setEnabled(canRentReturn && rented);
    removeBtn->setEnabled(canRemove && item->canBeRemoved());
}

int MainWindow::getSelectedEquipmentId(QTableWidget* targetTable) const {
    QTableWidget* tbl = targetTable ? targetTable : tableWidget;
    if (!tbl) {
        return -1;
    }

    int currentRow = tbl->currentRow();
    QTableWidgetItem* idItem = (currentRow >= 0) ? tbl->item(currentRow, 0) : nullptr;
    if (!idItem) {
        return -1;
    }

    bool ok = false;
    int id = idItem->text().toInt(&ok);
    return ok ? id : -1;
}


QString MainWindow::getSelectedRenterName() const {
    int currentRow = tableWidget->currentRow();
    if (currentRow < 0 || !tableWidget->item(currentRow, 8)) return "";
    return tableWidget->item(currentRow, 8)->text().trimmed();
}

QString MainWindow::promptSelectImageFile(const QString& title) {
    return QFileDialog::getOpenFileName(
        this,
        title,
        QDir::homePath(),
        "Изображения (*.png *.jpg *.jpeg *.webp *.bmp);;Все файлы (*)"
    );
}

void MainWindow::onChooseNewEquipmentImage() {
    QString path = promptSelectImageFile("Выберите изображение инвентаря");
    if (path.isEmpty()) return;
    pendingNewImagePath = path;
    newImageNameLabel->setText(QFileInfo(path).fileName());
}

QWidget* MainWindow::createRowImageButtonWidget(int equipmentId, bool hasImage) {
    QWidget* container = new QWidget();
    QHBoxLayout* lay = new QHBoxLayout(container);
    lay->setContentsMargins(4, 2, 4, 2);
    lay->setAlignment(Qt::AlignCenter);

    QPushButton* btn = new QPushButton(hasImage ? "Просмотр" : "Добавить фото");
    btn->setObjectName("secondaryBtn");
    btn->setStyleSheet("padding: 3px 8px; font-size: 12px;");

    connect(btn, &QPushButton::clicked, this, [this, equipmentId]() {
        onViewOrAddEquipmentImage(equipmentId);
    });

    lay->addWidget(btn);
    return container;
}

void MainWindow::onViewOrAddEquipmentImage(int equipmentId) {
    auto item = rentalService->findEquipment(equipmentId);
    if (!item) return;

    QString path = QString::fromStdString(item->getImagePath());
    if (path.isEmpty() || !QFileInfo::exists(path)) {
        QMessageBox msgBox(this);
        msgBox.setWindowTitle("Изображение отсутствует");
        msgBox.setIcon(QMessageBox::Information);
        msgBox.setText(QString("Для позиции «%1» изображение ещё не добавлено.\nДобавить фото сейчас?")
                           .arg(QString::fromStdString(item->getFullTitle())));
        QPushButton* addNowBtn = msgBox.addButton("Добавить фото", QMessageBox::AcceptRole);
        msgBox.addButton("Отмена", QMessageBox::RejectRole);
        msgBox.exec();

        if (msgBox.clickedButton() != addNowBtn) return;

        QString selectedPath = promptSelectImageFile("Выберите фото для инвентаря");
        if (selectedPath.isEmpty()) return;

        try {
            rentalService->setEquipmentImage(equipmentId, selectedPath.toStdString());
            rentalService->saveState();
            refreshAllViews();
            openImageViewerDialog(equipmentId, selectedPath);
        } catch (const RentalException& e) {
            QMessageBox::warning(this, "Ошибка сохранения фото", e.what());
        }
        return;
    }

    openImageViewerDialog(equipmentId, path);
}

void MainWindow::openImageViewerDialog(int equipmentId, const QString& filePath) {
    auto item = rentalService->findEquipment(equipmentId);
    if (!item) return;

    QPixmap pixmap(filePath);
    if (pixmap.isNull()) {
        QMessageBox::warning(this, "Ошибка открытия", "Не удалось загрузить изображение из файла:\n" + filePath);
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle(QString("Фото инвентаря — %1").arg(QString::fromStdString(item->getFullTitle())));
    dlg.resize(620, 520);

    QVBoxLayout* lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(16, 16, 16, 16);
    lay->setSpacing(12);

    QLabel* titleLbl = new QLabel(
        QString("<b>#%1 %2</b> <span style='color:#64748b;'>(%3)</span>")
            .arg(item->getId())
            .arg(QString::fromStdString(item->getFullTitle()).toHtmlEscaped())
            .arg(QFileInfo(filePath).fileName().toHtmlEscaped())
    );
    lay->addWidget(titleLbl);

    QLabel* imgView = new QLabel(&dlg);
    imgView->setAlignment(Qt::AlignCenter);
    imgView->setStyleSheet("background-color: #ffffff; border: 1px solid #dbe2ea; border-radius: 8px; padding: 8px;");
    imgView->setPixmap(pixmap.scaled(560, 380, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    lay->addWidget(imgView, 1);

    QHBoxLayout* btnLay = new QHBoxLayout();
    QPushButton* replaceBtn = new QPushButton("Заменить фото", &dlg);
    replaceBtn->setObjectName("secondaryBtn");

    QPushButton* closeBtn = new QPushButton("Закрыть", &dlg);
    closeBtn->setObjectName("primaryBtn");

    btnLay->addWidget(replaceBtn);
    btnLay->addStretch();
    btnLay->addWidget(closeBtn);
    lay->addLayout(btnLay);

    connect(replaceBtn, &QPushButton::clicked, &dlg, [this, &dlg, equipmentId]() {
        QString newPath = promptSelectImageFile("Выберите новое фото для инвентаря");
        if (newPath.isEmpty()) return;
        try {
            rentalService->setEquipmentImage(equipmentId, newPath.toStdString());
            rentalService->saveState();
            refreshAllViews();
            dlg.accept();
            openImageViewerDialog(equipmentId, newPath);
        } catch (const RentalException& e) {
            QMessageBox::warning(this, "Ошибка обновления фото", e.what());
        }
    });
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

    dlg.exec();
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
        int id = rentalService->getNextEquipmentId();
        std::string manufacturer = rawManufacturer.toStdString();
        std::string name = rawName.toStdString();
        Tariff tr(rateSpin->value(), depositSpin->value());
        int catIdx = categoryCombo->currentIndex();

        std::shared_ptr<EquipmentCategory> cat;
        if (catIdx == 0) {
            cat = std::make_shared<WinterCategory>(winterSizeSpin->value(), "Трасса");
        } else if (catIdx == 1) {
            cat = std::make_shared<CyclingCategory>(cyclingMaterialCombo->currentText().toStdString(), 29);
        } else {
            cat = std::make_shared<WaterCategory>(waterJacketCheck->isChecked(), 120);
        }

        auto newItem = std::make_shared<SportEquipment>(
            id, manufacturer, name, tr, cat, pendingNewImagePath.toStdString(), costPriceSpin->value()
        );
        rentalService->addEquipment(newItem);

        manufacturerEdit->clear();
        nameEdit->clear();
        costPriceSpin->setValue(0.0);
        pendingNewImagePath.clear();
        newImageNameLabel->setText("Не выбрано");
        clearValidationError(manufacturerEdit, manufacturerErrorLabel);
        clearValidationError(nameEdit, nameErrorLabel);
        refreshAllViews();
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка добавления", e.what());
    }
}

void MainWindow::onEditTableCellClicked(int, int) {
    // Прямое редактирование ячеек таблицы выполняется автоматически
}

void MainWindow::onEditTableItemChanged(QTableWidgetItem* item) {
    if (isPopulatingEditTable || !item) return;

    int row = item->row();
    if (row < 0 || row >= editTableWidget->rowCount()) return;

    QTableWidgetItem* idCell = editTableWidget->item(row, 0);
    if (!idCell) return;
    int id = idCell->text().toInt();
    auto eq = rentalService->findEquipment(id);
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

        rentalService->updateEquipment(
            id,
            mfgStr.toStdString(),
            nameStr.toStdString(),
            rateVal,
            depVal,
            specStr.toStdString()
        );
        refreshRentalTable();
        refreshCalendarTable();
        refreshLogs();
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка редактирования", e.what());
        refreshEditTable();
    }
}

void MainWindow::onRemoveEquipment() {
    int id = getSelectedEquipmentId(editTableWidget);
    if (id < 0) {
        QMessageBox::information(this, "Внимание", "Выберите позицию в таблице каталога для списания.");
        return;
    }

    auto item = rentalService->findEquipment(id);
    if (item) {
        QMessageBox confirmBox(this);
        confirmBox.setWindowTitle("Подтверждение списания");
        confirmBox.setIcon(QMessageBox::Question);
        confirmBox.setText(QString("Списать и удалить позицию «%1» (ID #%2)?")
                               .arg(QString::fromStdString(item->getFullTitle()),
                                    QString::number(id)));
        QPushButton* yesBtn = confirmBox.addButton("Да", QMessageBox::YesRole);
        QPushButton* noBtn = confirmBox.addButton("Нет", QMessageBox::NoRole);
        confirmBox.setDefaultButton(noBtn);
        confirmBox.exec();

        if (confirmBox.clickedButton() != yesBtn) return;
    }

    try {
        rentalService->removeEquipment(id);
        refreshAllViews();
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка удаления", e.what());
    }
}

void MainWindow::onRentEquipment() {
    int id = getSelectedEquipmentId(tableWidget);
    auto item = (id > 0) ? rentalService->findEquipment(id) : nullptr;
    if (!item) {
        QMessageBox::information(this, "Внимание", "Выберите свободный инвентарь в таблице.");
        return;
    }

    QString catName = QString::fromStdString(item->getCategoryName());
    PriceFactorInfo factorInfo = weatherService
        ? weatherService->factorForCategory(catName)
        : PriceFactorInfo{};
    double mult = factorInfo.multiplier;

    QDialog dlg(this);
    dlg.setWindowTitle("Выдача инвентаря в прокат");
    dlg.resize(520, 440);
    dlg.setMinimumSize(490, 410);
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

    QLabel* itemTitle = new QLabel(QString("<b>%1</b> (залог: %2 Br)")
                                     .arg(QString::fromStdString(item->getFullTitle()).toHtmlEscaped())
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
    QWidget* phoneBox = makeValidatedField("+375 (29) 123-45-67", "Укажите корректный номер телефона.", phoneInput, phoneError);

    QLineEdit* emailInput = nullptr;
    QLabel* emailError = nullptr;
    QWidget* emailBox = makeValidatedField("client@example.com", "Укажите корректную электронную почту.", emailInput, emailError);

    connect(clientInput, &QLineEdit::editingFinished, &dlg, [this, clientInput, phoneInput, emailInput]() {
        QString name = clientInput->text().trimmed();
        if (name.isEmpty()) return;
        Client found = rentalService->findClient(name.toStdString());
        if (!found.getPhone().empty() && phoneInput->text().trimmed().isEmpty()) {
            phoneInput->setText(QString::fromStdString(found.getPhone()));
        }
        if (!found.getEmail().empty() && emailInput->text().trimmed().isEmpty()) {
            emailInput->setText(QString::fromStdString(found.getEmail()));
        }
    });

    QSpinBox* hoursInput = new QSpinBox(&dlg);
    hoursInput->setRange(1, 168);
    hoursInput->setValue(2);
    hoursInput->setSuffix(" ч.");

    QLabel* factorPreviewLabel = new QLabel(
        QString("<b>%1</b> <span style='color:#475569;'>(%2)</span>")
            .arg(factorInfo.badgeText.toHtmlEscaped())
            .arg(factorInfo.reasonText.toHtmlEscaped()),
        &dlg
    );
    factorPreviewLabel->setWordWrap(true);

    QLabel* estCostLabel = new QLabel(&dlg);
    estCostLabel->setWordWrap(true);

    auto updateCostPreview = [item, hoursInput, estCostLabel, mult]() {
        try {
            double baseCost = item->calculateCost(hoursInput->value());
            double finalCost = baseCost * mult;
            if (std::abs(mult - 1.0) > 1e-6) {
                estCostLabel->setText(
                    QString("<b>%1 Br</b> <span style='color:#64748b;'>(базовая: %2 Br, коэфф.: %3)</span>")
                        .arg(finalCost, 0, 'f', 2)
                        .arg(baseCost, 0, 'f', 2)
                        .arg(mult, 0, 'f', 2)
                );
            } else {
                estCostLabel->setText(QString("<b>%1 Br</b>").arg(finalCost, 0, 'f', 2));
            }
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
    form->addRow("Погодный фактор:", factorPreviewLabel);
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
        Client client(
            clientInput->text().trimmed().toStdString(),
            phoneInput->text().trimmed().toStdString(),
            emailInput->text().trimmed().toStdString()
        );
        rentalService->rentEquipment(id, client, hoursInput->value(), mult);
        refreshAllViews();
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка проката", e.what());
    }
}

void MainWindow::onReturnEquipment() {
    int id = getSelectedEquipmentId(tableWidget);
    auto item = (id > 0) ? rentalService->findEquipment(id) : nullptr;
    if (!item) {
        QMessageBox::information(this, "Внимание", "Выберите инвентарь, находящийся в прокате.");
        return;
    }

    QString catName = QString::fromStdString(item->getCategoryName());
    PriceFactorInfo factorInfo = weatherService
        ? weatherService->factorForCategory(catName)
        : PriceFactorInfo{};
    double mult = factorInfo.multiplier;

    int suggestedHours = rentalService->estimateElapsedHours(id);

    QDialog dlg(this);
    dlg.setWindowTitle("Приёмка инвентаря и расчёт");
    dlg.resize(520, 420);
    dlg.setMinimumSize(490, 390);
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

    QLabel* itemLbl = new QLabel(QString("<b>%1</b>")
                                   .arg(QString::fromStdString(item->getFullTitle()).toHtmlEscaped()));
    itemLbl->setWordWrap(true);
    QLabel* clientLbl = new QLabel(QString::fromStdString(item->getCurrentClient().getFormattedSummary()).toHtmlEscaped());
    clientLbl->setWordWrap(true);
    QLabel* depositLbl = new QLabel(QString("%1 Br").arg(item->getDeposit(), 0, 'f', 2));

    QLabel* factorLbl = new QLabel(
        QString("<b>%1</b> <span style='color:#475569;'>(%2)</span>")
            .arg(factorInfo.badgeText.toHtmlEscaped())
            .arg(factorInfo.reasonText.toHtmlEscaped()),
        &dlg
    );
    factorLbl->setWordWrap(true);

    QSpinBox* hoursSpin = new QSpinBox(&dlg);
    hoursSpin->setRange(1, 500);
    hoursSpin->setValue(suggestedHours);
    hoursSpin->setSuffix(" ч.");

    QLabel* rentalCostLbl = new QLabel(&dlg);
    rentalCostLbl->setWordWrap(true);
    QLabel* settlementLbl = new QLabel(&dlg);
    settlementLbl->setWordWrap(true);

    auto refreshCalc = [item, hoursSpin, rentalCostLbl, settlementLbl, mult]() {
        double baseCost = item->calculateCost(hoursSpin->value());
        double cost = baseCost * mult;
        double dep = item->getDeposit();

        if (std::abs(mult - 1.0) > 1e-6) {
            rentalCostLbl->setText(
                QString("<b>%1 Br</b> <span style='color:#64748b;'>(базовая: %2 Br, коэфф.: %3)</span>")
                    .arg(cost, 0, 'f', 2)
                    .arg(baseCost, 0, 'f', 2)
                    .arg(mult, 0, 'f', 2)
            );
        } else {
            rentalCostLbl->setText(QString("<b>%1 Br</b>").arg(cost, 0, 'f', 2));
        }

        if (cost > dep) {
            settlementLbl->setText(QString("<span style='color:#dc2626;font-weight:600;'>К доплате сверх залога: %1 Br</span>")
                                       .arg(cost - dep, 0, 'f', 2));
        } else {
            settlementLbl->setText(QString("<span style='color:#15803d;font-weight:600;'>Вернуть из залога: %1 Br</span>")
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
    form->addRow("Погодный фактор:", factorLbl);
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
        ReturnCalculation summary = rentalService->returnEquipment(id, hoursSpin->value(), mult);
        refreshAllViews();

        QString msg = QString("Инвентарь принят.\n"
                              "Фактическое время: %1 ч.\n"
                              "Коэффициент: x%2\n"
                              "Стоимость аренды: %3 Br\n"
                              "Внесённый залог: %4 Br\n")
                          .arg(summary.getActualHours())
                          .arg(mult, 0, 'f', 2)
                          .arg(summary.getRentalCost(), 0, 'f', 2)
                          .arg(summary.getDeposit(), 0, 'f', 2);

        if (summary.requiresExtraPayment()) {
            msg += QString("К доплате сверх залога: %1 Br").arg(summary.getExtraPayment(), 0, 'f', 2);
        } else {
            msg += QString("Вернуть клиенту из залога: %1 Br").arg(summary.getDepositRefund(), 0, 'f', 2);
        }

        QMessageBox::information(this, "Расчёт возврата", msg);
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка возврата", e.what());
    }
}

void MainWindow::onSortByPrice() {
    rentalService->sortEquipmentByPrice(sortAscending);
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

void MainWindow::showOrderDetailsDialog(int equipmentId,
                                        const std::vector<Rental>& rentals,
                                        const QDate& contextDate) {
    if (!rentalService || rentals.empty()) return;

    auto item = rentalService->findEquipment(equipmentId);
    if (!item) return;

    QDialog dlg(this);
    dlg.setWindowTitle(QString("Информация о заказе — %1").arg(contextDate.toString("dd.MM.yyyy")));
    dlg.resize(520, rentals.size() > 1 ? 470 : 360);
    dlg.setMinimumSize(460, 320);
    dlg.setStyleSheet(R"(
        QDialog {
            background-color: #f8fafc;
        }
        QGroupBox {
            background-color: #ffffff;
            border: 1px solid #dbe2ea;
            border-radius: 8px;
            margin-top: 10px;
            padding-top: 12px;
            font-weight: 700;
            color: #0f172a;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 6px;
        }
        QLabel {
            font-size: 13px;
            color: #1e293b;
        }
        QPushButton {
            font-size: 13px;
            min-height: 32px;
            padding: 5px 14px;
            border-radius: 6px;
            font-weight: 600;
        }
    )");

    QVBoxLayout* mainLay = new QVBoxLayout(&dlg);
    mainLay->setContentsMargins(16, 14, 16, 16);
    mainLay->setSpacing(12);

    QLabel* headerLbl = new QLabel(
        QString("<span style='font-size:15px; font-weight:700; color:#0f172a;'>#%1 %2</span><br>"
                "<span style='color:#64748b;'>Категория: %3 • %4 • Дата: <b>%5</b></span>")
            .arg(item->getId())
            .arg(QString::fromStdString(item->getFullTitle()).toHtmlEscaped())
            .arg(QString::fromStdString(item->getCategoryName()).toHtmlEscaped())
            .arg(QString::fromStdString(item->getSpecsDescription()).toHtmlEscaped())
            .arg(contextDate.toString("dd.MM.yyyy"))
    );
    headerLbl->setWordWrap(true);
    headerLbl->setStyleSheet("background-color: #ffffff; border: 1px solid #dbe2ea; border-radius: 8px; padding: 10px 12px;");
    mainLay->addWidget(headerLbl);

    for (size_t i = 0; i < rentals.size(); ++i) {
        const auto& r = rentals[i];
        QString boxTitle = (rentals.size() > 1)
            ? QString("Заказ #%1").arg(i + 1)
            : "Детали заказа";

        QGroupBox* orderBox = new QGroupBox(boxTitle, &dlg);
        QFormLayout* form = new QFormLayout(orderBox);
        form->setSpacing(8);
        form->setContentsMargins(14, 14, 14, 12);

        QString statusBadge = r.isCompleted()
            ? "<span style='color:#2563eb; font-weight:700;'>Завершён (возвращён)</span>"
            : "<span style='color:#16a34a; font-weight:700;'>Активен (в прокате)</span>";

        QLabel* statusVal = new QLabel(statusBadge, orderBox);
        QLabel* clientVal = new QLabel(QString("<b>%1</b>").arg(QString::fromStdString(r.getClient().getFullName()).toHtmlEscaped()), orderBox);
        QLabel* phoneVal = new QLabel(QString::fromStdString(r.getClient().getPhone().empty() ? "—" : r.getClient().getPhone()), orderBox);
        QLabel* emailVal = new QLabel(QString::fromStdString(r.getClient().getEmail().empty() ? "—" : r.getClient().getEmail()), orderBox);
        QLabel* startVal = new QLabel(QString::fromStdString(r.getFormattedStart()), orderBox);
        QLabel* endVal = new QLabel(QString::fromStdString(r.getFormattedEnd()), orderBox);
        QLabel* durationVal = new QLabel(QString("%1 ч.").arg(r.getHours()), orderBox);
        QLabel* moneyVal = new QLabel(
            QString("<b>%1 Br</b> <span style='color:#64748b;'>(тариф: %2 Br/ч, залог: %3 Br)</span>")
                .arg(r.getTotalCost(), 0, 'f', 2)
                .arg(r.getTariff().getHourlyRate(), 0, 'f', 2)
                .arg(r.getTariff().getDeposit(), 0, 'f', 2),
            orderBox
        );

        form->addRow("Статус:", statusVal);
        form->addRow("Клиент:", clientVal);
        form->addRow("Телефон:", phoneVal);
        form->addRow("Эл. почта:", emailVal);
        form->addRow("Выдан:", startVal);
        form->addRow("Возврат:", endVal);
        form->addRow("Длительность:", durationVal);
        form->addRow("Стоимость:", moneyVal);

        mainLay->addWidget(orderBox);
    }

    mainLay->addStretch();

    QHBoxLayout* btnLay = new QHBoxLayout();
    QPushButton* goCatalogBtn = new QPushButton("Перейти к позиции в каталоге", &dlg);
    goCatalogBtn->setStyleSheet("background-color: #2563eb; color: #ffffff;");

    QPushButton* closeBtn = new QPushButton("Закрыть", &dlg);
    closeBtn->setStyleSheet("background-color: #e2e8f0; color: #1e293b;");

    btnLay->addWidget(goCatalogBtn);
    btnLay->addStretch();
    btnLay->addWidget(closeBtn);
    mainLay->addLayout(btnLay);

    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(goCatalogBtn, &QPushButton::clicked, &dlg, [this, &dlg, equipmentId]() {
        dlg.accept();
        navList->setCurrentRow(0);
        for (int r = 0; r < tableWidget->rowCount(); ++r) {
            if (tableWidget->item(r, 0) && tableWidget->item(r, 0)->text().toInt() == equipmentId) {
                tableWidget->selectRow(r);
                break;
            }
        }
    });

    dlg.exec();
}

void MainWindow::onCalendarCellClicked(int row, int column) {
    if (row < 0 || column <= 0) return;

    QTableWidgetItem* equipCell = calendarTable->item(row, 0);
    if (!equipCell) return;

    int equipmentId = equipCell->data(Qt::UserRole).toInt();
    auto item = rentalService->findEquipment(equipmentId);
    if (!item) return;

    QDate dayDate = calendarStartDate.addDays(column - 1);
    QDateTime dayStart(dayDate, QTime(0, 0, 0));
    QDateTime dayEnd = dayStart.addDays(1);
    qint64 dayStartSec = dayStart.toSecsSinceEpoch();
    qint64 dayEndSec = dayEnd.toSecsSinceEpoch();

    std::vector<Rental> matchedRentals;
    for (const auto& rec : rentalService->getAllRentals()) {
        if (rec.getEquipmentId() != equipmentId || rec.getStartTimestamp() == 0) continue;
        qint64 recStart = static_cast<qint64>(rec.getStartTimestamp());
        qint64 recEnd = static_cast<qint64>(rec.getEndTimestamp() > 0
            ? rec.getEndTimestamp()
            : (rec.getStartTimestamp() + static_cast<std::time_t>(rec.getHours()) * 3600));
        if (recEnd <= recStart) recEnd = recStart + 3600;

        if (recStart < dayEndSec && recEnd > dayStartSec) {
            matchedRentals.push_back(rec);
        }
    }

    if (matchedRentals.empty()) {
        return;
    }

    showOrderDetailsDialog(equipmentId, matchedRentals, dayDate);
}

void MainWindow::onOpenOrderDetails(int equipmentId) {
    if (!rentalService) return;

    std::vector<Rental> matchedRentals;
    for (const auto& rec : rentalService->getAllRentals()) {
        if (rec.getEquipmentId() == equipmentId && !rec.isCompleted()) {
            matchedRentals.push_back(rec);
        }
    }

    if (matchedRentals.empty()) {
        return;
    }

    showOrderDetailsDialog(equipmentId, matchedRentals, QDate::currentDate());
}

void MainWindow::onCompareWithPreviousMonth() {
    if (!rentalService) return;

    QDate today = QDate::currentDate();
    QDate curMonthStart(today.year(), today.month(), 1);
    QDate prevMonthStart = curMonthStart.addMonths(-1);

    int curYear = curMonthStart.year();
    int curMonth = curMonthStart.month();
    int prevYear = prevMonthStart.year();
    int prevMonth = prevMonthStart.month();

    std::map<int, QString> equipmentCategoryById;
    QStringList categories;
    auto registerCat = [&categories](const QString& c) {
        if (!c.isEmpty() && !categories.contains(c)) {
            categories.append(c);
        }
    };

    for (const auto& item : rentalService->getAllEquipment()) {
        if (!item) continue;
        QString cat = QString::fromStdString(item->getCategoryName());
        equipmentCategoryById[item->getId()] = cat;
        registerCat(cat);
    }

    double curRevenue = 0.0;
    double prevRevenue = 0.0;
    int curCount = 0;
    int prevCount = 0;

    std::map<QString, double> curByCat;
    std::map<QString, double> prevByCat;
    for (const QString& c : categories) {
        curByCat[c] = 0.0;
        prevByCat[c] = 0.0;
    }

    for (const auto& r : rentalService->getAllRentals()) {
        if (!r.isCompleted()) continue;

        std::time_t ts = (r.getEndTimestamp() > 0) ? r.getEndTimestamp() : r.getStartTimestamp();
        if (ts <= 0) continue;

        QDate dt = QDateTime::fromSecsSinceEpoch(static_cast<qint64>(ts)).date();
        QString catName = "Прочее";
        auto it = equipmentCategoryById.find(r.getEquipmentId());
        if (it != equipmentCategoryById.end() && !it->second.isEmpty()) {
            catName = it->second;
        }
        registerCat(catName);

        double amount = r.getTotalCost();
        if (dt.year() == curYear && dt.month() == curMonth) {
            curRevenue += amount;
            ++curCount;
            curByCat[catName] += amount;
        } else if (dt.year() == prevYear && dt.month() == prevMonth) {
            prevRevenue += amount;
            ++prevCount;
            prevByCat[catName] += amount;
        }
    }

    double diffRevenue = curRevenue - prevRevenue;
    QString diffText;
    QString diffColor;
    if (diffRevenue > 0.005) {
        diffColor = "#15803d";
        if (prevRevenue > 0.005) {
            double pct = (diffRevenue / prevRevenue) * 100.0;
            diffText = QString("+%1 Br (+%2%)").arg(diffRevenue, 0, 'f', 2).arg(pct, 0, 'f', 1);
        } else {
            diffText = QString("+%1 Br").arg(diffRevenue, 0, 'f', 2);
        }
    } else if (diffRevenue < -0.005) {
        diffColor = "#dc2626";
        if (prevRevenue > 0.005) {
            double pct = (std::abs(diffRevenue) / prevRevenue) * 100.0;
            diffText = QString("%1 Br (-%2%)").arg(diffRevenue, 0, 'f', 2).arg(pct, 0, 'f', 1);
        } else {
            diffText = QString("%1 Br").arg(diffRevenue, 0, 'f', 2);
        }
    } else {
        diffColor = "#475569";
        diffText = "0.00 Br (0.0%)";
    }

    QDialog dlg(this);
    dlg.setWindowTitle("Сравнение с прошлым месяцем");
    dlg.resize(680, 440);
    dlg.setMinimumSize(560, 360);
    dlg.setStyleSheet(R"(
        QDialog { background-color: #f8fafc; }
        QFrame#summaryCard {
            background-color: #ffffff;
            border: 1px solid #dbe2ea;
            border-radius: 8px;
        }
        QTableWidget {
            background-color: #ffffff;
            border: 1px solid #e2e8f0;
            border-radius: 6px;
        }
    )");

    QVBoxLayout* lay = new QVBoxLayout(&dlg);
    lay->setContentsMargins(16, 16, 16, 16);
    lay->setSpacing(12);

    QFrame* summaryCard = new QFrame(&dlg);
    summaryCard->setObjectName("summaryCard");
    QGridLayout* grid = new QGridLayout(summaryCard);
    grid->setContentsMargins(14, 12, 14, 12);
    grid->setSpacing(8);

    QString curTitle = QString("Текущий месяц (%1)").arg(curMonthStart.toString("MM.yyyy"));
    QString prevTitle = QString("Прошлый месяц (%1)").arg(prevMonthStart.toString("MM.yyyy"));

    grid->addWidget(new QLabel(QString("<b>%1:</b>").arg(curTitle.toHtmlEscaped())), 0, 0);
    grid->addWidget(new QLabel(QString("<b>%1 Br</b> (%2 завершённых)").arg(curRevenue, 0, 'f', 2).arg(curCount)), 0, 1);

    grid->addWidget(new QLabel(QString("<b>%1:</b>").arg(prevTitle.toHtmlEscaped())), 1, 0);
    grid->addWidget(new QLabel(QString("<b>%1 Br</b> (%2 завершённых)").arg(prevRevenue, 0, 'f', 2).arg(prevCount)), 1, 1);

    QLabel* diffLbl = new QLabel(QString("<span style='color:%1; font-weight:700;'>%2</span>")
                                   .arg(diffColor, diffText.toHtmlEscaped()));
    grid->addWidget(new QLabel("<b>Изменение выручки:</b>"), 2, 0);
    grid->addWidget(diffLbl, 2, 1);

    lay->addWidget(summaryCard);

    QTableWidget* cmpTable = new QTableWidget(static_cast<int>(categories.size()), 4, &dlg);
    cmpTable->setHorizontalHeaderLabels({
        "Категория",
        curMonthStart.toString("MM.yyyy") + " (Br)",
        prevMonthStart.toString("MM.yyyy") + " (Br)",
        "Разница (Br)"
    });
    cmpTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    cmpTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    cmpTable->setAlternatingRowColors(true);
    cmpTable->verticalHeader()->setVisible(false);

    for (int i = 0; i < categories.size(); ++i) {
        const QString& cat = categories[i];
        double cVal = curByCat[cat];
        double pVal = prevByCat[cat];
        double dVal = cVal - pVal;

        cmpTable->setItem(i, 0, new QTableWidgetItem(cat));
        cmpTable->setItem(i, 1, new QTableWidgetItem(QString::number(cVal, 'f', 2)));
        cmpTable->setItem(i, 2, new QTableWidgetItem(QString::number(pVal, 'f', 2)));

        QString dStr = (dVal > 0.005)
            ? QString("+%1").arg(dVal, 0, 'f', 2)
            : QString::number(dVal, 'f', 2);
        QTableWidgetItem* dItem = new QTableWidgetItem(dStr);
        if (dVal > 0.005) dItem->setForeground(QColor("#15803d"));
        else if (dVal < -0.005) dItem->setForeground(QColor("#dc2626"));
        cmpTable->setItem(i, 3, dItem);
    }

    lay->addWidget(cmpTable, 1);

    QPushButton* closeBtn = new QPushButton("Закрыть", &dlg);
    closeBtn->setObjectName("primaryBtn");
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    lay->addWidget(closeBtn, 0, Qt::AlignRight);

    dlg.exec();
}
void MainWindow::onCreateReport() {
    QString defaultName = QDir(QCoreApplication::applicationDirPath())
                              .filePath(QString("sportsEq_report_%1.txt")
                                            .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")));
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Сохранить текстовый отчёт",
        defaultName,
        "Текстовые файлы (*.txt);;Все файлы (*)"
    );
    if (fileName.isEmpty()) return;

    try {
        std::string savedPath = rentalService->createTextReport(fileName.toStdString());
        refreshLogs();
        QMessageBox::information(
            this,
            "Отчёт создан",
            QString("Текстовый отчёт успешно сохранён:\n%1").arg(QString::fromStdString(savedPath))
        );
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка создания отчёта", e.what());
    }
}
void MainWindow::applyRolePermissions() {
    const User* user = authService ? authService->getCurrentUser() : nullptr;
    if (currentUserLabel) {
        currentUserLabel->setText(
            user ? QString::fromStdString(user->getFormattedLabel()) : "Гость"
        );
    }

    bool canRental     = authService && authService->hasPermission(Permission::ViewRental);
    bool canEdit       = authService && authService->hasPermission(Permission::EditEquipment);
    bool canCalendar   = authService && authService->hasPermission(Permission::ViewCalendar);
    bool canFinance    = authService && authService->hasPermission(Permission::ViewFinance);
    bool canRentReturn = authService && authService->hasPermission(Permission::RentAndReturn);
    bool canRemove     = authService && authService->hasPermission(Permission::RemoveEquipment);
    bool canReport     = authService && authService->hasPermission(Permission::ExportReport);

    if (navList && navList->count() >= 5) {
        const bool tabAllowed[5] = {
            canRental,   // 0: Прокат и каталог
            canEdit,     // 1: Редактирование и добавление
            canCalendar, // 2: Календарь аренды
            canFinance,  // 3: Финансы
            true         // 4: Журнал событий
        };

        for (int i = 0; i < 5; ++i) {
            if (auto* item = navList->item(i)) {
                item->setHidden(!tabAllowed[i]);
            }
        }

        int curRow = navList->currentRow();
        if (curRow < 0 || curRow >= 5 || !tabAllowed[curRow]) {
            for (int i = 0; i < 5; ++i) {
                if (tabAllowed[i]) {
                    navList->setCurrentRow(i);
                    pagesStack->setCurrentIndex(i);
                    break;
                }
            }
        }
    }

    if (addEquipmentBtn) addEquipmentBtn->setEnabled(canEdit);
    if (editTableWidget) {
        editTableWidget->setEditTriggers(
            canEdit
                ? (QAbstractItemView::CurrentChanged | QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked)
                : QAbstractItemView::NoEditTriggers
        );
    }
    if (createReportFinBtn) createReportFinBtn->setEnabled(canReport);

    if (!canRentReturn) {
        if (rentBtn) rentBtn->setEnabled(false);
        if (returnBtn) returnBtn->setEnabled(false);
    }
    if (!canRemove && removeBtn) {
        removeBtn->setEnabled(false);
    }
    updateSelectionActions();
}

void MainWindow::onLogoutOrSwitchUser() {
    if (!authService) return;
    const User* prev = authService->getCurrentUser();
    if (prev && rentalService) {
        rentalService->recordSystemMessage("Выход из системы: " + prev->getFormattedLabel());
        rentalService->saveState();
    }
    authService->logout();
    hide();

    LoginDialog dlg(*authService, this);
    if (dlg.exec() == QDialog::Accepted && authService->isAuthenticated()) {
        if (rentalService) {
            rentalService->recordSystemMessage("Вход в систему: " + authService->getCurrentUser()->getFormattedLabel());
        }
        applyRolePermissions();
        refreshAllViews();
        show();
    } else {
        close();
    }
}
void MainWindow::setupClientsPage(QWidget* page) {
    QVBoxLayout* mainLay = new QVBoxLayout(page);
    mainLay->setContentsMargins(0, 0, 0, 0);
    mainLay->setSpacing(10);

    QFrame* topBar = new QFrame();
    topBar->setObjectName("topPanel");
    QHBoxLayout* topLay = new QHBoxLayout(topBar);
    topLay->setContentsMargins(12, 10, 12, 10);
    topLay->setSpacing(10);

    QLabel* titleLbl = new QLabel("Клиенты");
    titleLbl->setStyleSheet("font-size: 16px; font-weight: 700; color: #0f172a;");

    clientSearchEdit = new QLineEdit();
    clientSearchEdit->setPlaceholderText("Поиск по имени, телефону или почте...");
    clientSearchEdit->setClearButtonEnabled(true);

    clientActiveFilterCombo = new QComboBox();
    clientActiveFilterCombo->addItems({
        "Все клиенты",
        "С активным заказом",
        "Без активного заказа"
    });

    QPushButton* refreshBtn = new QPushButton("Обновить");
    refreshBtn->setObjectName("secondaryBtn");

    topLay->addWidget(titleLbl);
    topLay->addSpacing(8);
    topLay->addWidget(new QLabel("Поиск:"));
    topLay->addWidget(clientSearchEdit, 2);
    topLay->addWidget(new QLabel("Заказ сейчас:"));
    topLay->addWidget(clientActiveFilterCombo, 1);
    topLay->addWidget(refreshBtn);
    mainLay->addWidget(topBar);

    QGroupBox* box = new QGroupBox("Список клиентов (нажмите на ячейку для редактирования)");
    QVBoxLayout* boxLay = new QVBoxLayout(box);
    boxLay->setContentsMargins(10, 12, 10, 10);

    clientsTable = new QTableWidget(0, 5);
    clientsTable->setHorizontalHeaderLabels({"Имя", "Телефон", "Почта", "История", "Заказ"});
    clientsTable->setAlternatingRowColors(true);
    clientsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    clientsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    clientsTable->setEditTriggers(QAbstractItemView::CurrentChanged |
                                    QAbstractItemView::DoubleClicked |
                                    QAbstractItemView::SelectedClicked);
    clientsTable->verticalHeader()->setVisible(false);
    clientsTable->verticalHeader()->setDefaultSectionSize(36);

    QHeaderView* hdr = clientsTable->horizontalHeader();
    hdr->setSectionResizeMode(0, QHeaderView::Stretch);
    hdr->setSectionResizeMode(1, QHeaderView::Fixed);
    hdr->setSectionResizeMode(2, QHeaderView::Stretch);
    hdr->setSectionResizeMode(3, QHeaderView::Fixed);
    hdr->setSectionResizeMode(4, QHeaderView::Fixed);

    clientsTable->setColumnWidth(1, 200);
    clientsTable->setColumnWidth(3, 96);
    clientsTable->setColumnWidth(4, 96);

    boxLay->addWidget(clientsTable);
    mainLay->addWidget(box, 1);

    connect(clientSearchEdit, &QLineEdit::textChanged, this, &MainWindow::refreshClientsTable);
    connect(clientActiveFilterCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::refreshClientsTable);
    connect(refreshBtn, &QPushButton::clicked, this, &MainWindow::refreshClientsTable);
    connect(clientsTable, &QTableWidget::itemChanged, this, &MainWindow::onClientsTableItemChanged);
}

void MainWindow::refreshClientsTable() {
    if (!rentalService || !clientsTable) return;

    std::set<QString> activeClientNames;
    std::map<QString, int> activeClientEquipmentId;

    for (const auto& r : rentalService->getAllRentals()) {
        if (!r.isCompleted()) {
            QString cname = QString::fromStdString(r.getClient().getFullName()).trimmed();
            if (!cname.isEmpty()) {
                activeClientNames.insert(cname);
                if (activeClientEquipmentId.find(cname) == activeClientEquipmentId.end()) {
                    activeClientEquipmentId[cname] = r.getEquipmentId();
                }
            }
        }
    }
    for (const auto& item : rentalService->getAllEquipment()) {
        if (item && item->isRented()) {
            QString cname = QString::fromStdString(item->getCurrentClient().getFullName()).trimmed();
            if (!cname.isEmpty()) {
                activeClientNames.insert(cname);
                if (activeClientEquipmentId.find(cname) == activeClientEquipmentId.end()) {
                    activeClientEquipmentId[cname] = item->getId();
                }
            }
        }
    }

    QString query = clientSearchEdit ? clientSearchEdit->text().trimmed().toLower() : QString();
    int filterMode = clientActiveFilterCombo ? clientActiveFilterCombo->currentIndex() : 0;

    std::vector<std::string> names = rentalService->getKnownClientNames();

    const bool prevBlocked = clientsTable->blockSignals(true);
    clientsTable->setRowCount(0);

    for (const auto& rawName : names) {
        Client cl = rentalService->findClient(rawName);
        QString fullName = QString::fromStdString(
            cl.getFullName().empty() ? rawName : cl.getFullName()
        );
        QString phone = QString::fromStdString(cl.getPhone());
        QString email = QString::fromStdString(cl.getEmail());

        QString trimmedName = fullName.trimmed();
        bool hasActiveOrder = (activeClientNames.find(trimmedName) != activeClientNames.end());

        if (filterMode == 1 && !hasActiveOrder) continue;
        if (filterMode == 2 && hasActiveOrder) continue;

        if (!query.isEmpty() &&
            !fullName.toLower().contains(query) &&
            !phone.toLower().contains(query) &&
            !email.toLower().contains(query)) {
            continue;
        }

        int row = clientsTable->rowCount();
        clientsTable->insertRow(row);

        QTableWidgetItem* nameItem = new QTableWidgetItem(fullName);
        nameItem->setData(Qt::UserRole, fullName);
        if (hasActiveOrder) {
            nameItem->setToolTip("Есть активный заказ в данный момент");
        }

        QTableWidgetItem* phoneItem = new QTableWidgetItem(phone);
        QTableWidgetItem* emailItem = new QTableWidgetItem(email);

        clientsTable->setItem(row, 0, nameItem);
        clientsTable->setItem(row, 1, phoneItem);
        clientsTable->setItem(row, 2, emailItem);

        QWidget* btnContainer = new QWidget();
        QHBoxLayout* btnLay = new QHBoxLayout(btnContainer);
        btnLay->setContentsMargins(4, 2, 4, 2);
        btnLay->setAlignment(Qt::AlignCenter);

        QPushButton* histBtn = new QPushButton("История");
        histBtn->setObjectName("secondaryBtn");
        histBtn->setStyleSheet("padding: 3px 10px; font-size: 12px;");
        connect(histBtn, &QPushButton::clicked, this, [this, fullName]() {
            onOpenClientHistory(fullName);
        });

        btnLay->addWidget(histBtn);
        clientsTable->setCellWidget(row, 3, btnContainer);

        if (hasActiveOrder && activeClientEquipmentId.find(trimmedName) != activeClientEquipmentId.end()) {
            int eqId = activeClientEquipmentId[trimmedName];

            QWidget* orderContainer = new QWidget();
            QHBoxLayout* orderLay = new QHBoxLayout(orderContainer);
            orderLay->setContentsMargins(4, 2, 4, 2);
            orderLay->setAlignment(Qt::AlignCenter);

            QPushButton* orderBtn = new QPushButton("Заказ");
            orderBtn->setObjectName("primaryBtn");
            orderBtn->setStyleSheet("padding: 3px 10px; font-size: 12px;");
            connect(orderBtn, &QPushButton::clicked, this, [this, eqId]() {
                onOpenOrderDetails(eqId);
            });

            orderLay->addWidget(orderBtn);
            clientsTable->setCellWidget(row, 4, orderContainer);
        } else {
            QTableWidgetItem* noOrderItem = new QTableWidgetItem("—");
            noOrderItem->setTextAlignment(Qt::AlignCenter);
            noOrderItem->setForeground(QColor("#94a3b8"));
            clientsTable->setItem(row, 4, noOrderItem);
        }
    }

    clientsTable->blockSignals(prevBlocked);
}

void MainWindow::onClientsTableItemChanged(QTableWidgetItem* item) {
    if (!item || !rentalService || !clientsTable) return;
    int row = item->row();
    if (row < 0 || row >= clientsTable->rowCount()) return;

    QTableWidgetItem* nameCell = clientsTable->item(row, 0);
    QTableWidgetItem* phoneCell = clientsTable->item(row, 1);
    QTableWidgetItem* emailCell = clientsTable->item(row, 2);
    if (!nameCell || !phoneCell || !emailCell) return;

    QString originalName = nameCell->data(Qt::UserRole).toString();
    QString newName = nameCell->text().trimmed();
    QString newPhone = phoneCell->text().trimmed();
    QString newEmail = emailCell->text().trimmed();

    try {
        if (newName.isEmpty()) {
            throw InvalidDataException("Имя клиента не может быть пустым.");
        }
        static const QRegularExpression phoneRegex(R"(^\+?[0-9\s\-\(\)]{7,20}$)");
        if (!newPhone.isEmpty() && !phoneRegex.match(newPhone).hasMatch()) {
            throw InvalidDataException("Некорректный формат телефона.");
        }
        static const QRegularExpression emailRegex(R"(^[^\s@]+@[^\s@]+\.[^\s@]+$)");
        if (!newEmail.isEmpty() && !emailRegex.match(newEmail).hasMatch()) {
            throw InvalidDataException("Некорректный формат электронной почты.");
        }

        rentalService->updateClient(
            originalName.toStdString(),
            newName.toStdString(),
            newPhone.toStdString(),
            newEmail.toStdString()
        );
        rentalService->saveState();
        refreshClientsTable();
        refreshLogs();
    } catch (const RentalException& e) {
        QMessageBox::warning(this, "Ошибка редактирования клиента", e.what());
        refreshClientsTable();
    }
}

void MainWindow::onOpenClientHistory(const QString& clientName) {
    if (!rentalService || clientName.trimmed().isEmpty()) return;

    auto records = rentalService->getClientHistory(clientName.toStdString());
    Client info = rentalService->findClient(clientName.toStdString());

    QDialog dlg(this);
    dlg.setWindowTitle("История проката: " + clientName);
    dlg.resize(900, 440);
    QVBoxLayout* layout = new QVBoxLayout(&dlg);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(10);

    QLabel* clientHeader = new QLabel(
        QString("<b>Клиент:</b> %1 &nbsp;&nbsp;|&nbsp;&nbsp; <b>Телефон:</b> %2 &nbsp;&nbsp;|&nbsp;&nbsp; <b>Эл. почта:</b> %3")
            .arg(clientName.toHtmlEscaped())
            .arg(QString::fromStdString(info.getPhone().empty() ? "-" : info.getPhone()).toHtmlEscaped())
            .arg(QString::fromStdString(info.getEmail().empty() ? "-" : info.getEmail()).toHtmlEscaped())
    );
    clientHeader->setStyleSheet("background-color: #ffffff; border: 1px solid #dbe2ea; border-radius: 6px; padding: 8px 12px;");
    layout->addWidget(clientHeader);

    QTableWidget* histTable = new QTableWidget(static_cast<int>(records.size()), 7, &dlg);
    histTable->setHorizontalHeaderLabels({
        "ID инв.", "Инвентарь", "Выдан", "Возврат", "Часов", "Залог (Br)", "Сумма (Br)"
    });
    histTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    histTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    histTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    histTable->setAlternatingRowColors(true);

    for (size_t i = 0; i < records.size(); ++i) {
        const auto& r = records[i];
        int row = static_cast<int>(i);
        histTable->setItem(row, 0, new QTableWidgetItem(QString::number(r.getEquipmentId())));
        histTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(r.getEquipmentTitle())));
        histTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(r.getFormattedStart())));
        histTable->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(r.getFormattedEnd())));
        histTable->setItem(row, 4, new QTableWidgetItem(QString::number(r.getHours())));
        histTable->setItem(row, 5, new QTableWidgetItem(QString::number(r.getTariff().getDeposit(), 'f', 2)));
        histTable->setItem(row, 6, new QTableWidgetItem(QString::number(r.getTotalCost(), 'f', 2)));
    }

    layout->addWidget(histTable);
    QPushButton* closeBtn = new QPushButton("Закрыть", &dlg);
    closeBtn->setObjectName("secondaryBtn");
    connect(closeBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
    layout->addWidget(closeBtn);
    dlg.exec();
}
void MainWindow::setupFinancePage(QWidget* page) {
    QVBoxLayout* outerLay = new QVBoxLayout(page);
    outerLay->setContentsMargins(0, 0, 0, 0);
    outerLay->setSpacing(0);

    QScrollArea* scrollArea = new QScrollArea(page);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    QWidget* contentWidget = new QWidget();
    QVBoxLayout* mainLay = new QVBoxLayout(contentWidget);
    mainLay->setContentsMargins(2, 2, 8, 12);
    mainLay->setSpacing(12);

    QFrame* topBar = new QFrame();
    topBar->setObjectName("topPanel");
    QHBoxLayout* topLay = new QHBoxLayout(topBar);
    topLay->setContentsMargins(14, 10, 14, 10);
    topLay->setSpacing(8);

    QLabel* titleLbl = new QLabel("Финансы и аналитика");
    titleLbl->setStyleSheet("font-size: 16px; font-weight: 700; color: #0f172a;");

    QPushButton* refreshFinBtn = new QPushButton("Обновить");
    refreshFinBtn->setObjectName("secondaryBtn");

    QPushButton* comparePrevMonthBtn = new QPushButton("Сравнить с прошлым месяцем");
    comparePrevMonthBtn->setObjectName("secondaryBtn");

    createReportFinBtn = new QPushButton("Создать отчёт TXT");
    createReportFinBtn->setObjectName("secondaryBtn");

    createPdfReportBtn = new QPushButton("Создать отчёт PDF");
    createPdfReportBtn->setObjectName("primaryBtn");

    topLay->addWidget(titleLbl);
    topLay->addStretch();
    topLay->addWidget(refreshFinBtn);
    topLay->addWidget(comparePrevMonthBtn);
    topLay->addWidget(createReportFinBtn);
    topLay->addWidget(createPdfReportBtn);
    mainLay->addWidget(topBar);

    QGridLayout* kpiGrid = new QGridLayout();
    kpiGrid->setSpacing(10);

    auto makeKpiCard = [](const QString& caption, QLabel*& outValueLbl) -> QFrame* {
        QFrame* card = new QFrame();
        card->setObjectName("cardPanel");
        QVBoxLayout* lay = new QVBoxLayout(card);
        lay->setContentsMargins(14, 12, 14, 12);
        lay->setSpacing(4);

        QLabel* cap = new QLabel(caption);
        cap->setObjectName("mutedLabel");

        outValueLbl = new QLabel("0.00 Br");
        outValueLbl->setStyleSheet("font-size: 18px; font-weight: 700; color: #0f172a;");

        lay->addWidget(cap);
        lay->addWidget(outValueLbl);
        return card;
    };

    kpiGrid->addWidget(makeKpiCard("Выручка (завершённые)", finCompletedRevenueLabel), 0, 0);
    kpiGrid->addWidget(makeKpiCard("Затраты (себестоимость)", finTotalCostLabel), 0, 1);
    kpiGrid->addWidget(makeKpiCard("Прибыль / убыток", finNetProfitLabel), 0, 2);
    kpiGrid->addWidget(makeKpiCard("План в активном прокате", finActiveRevenueLabel), 1, 0);
    kpiGrid->addWidget(makeKpiCard("Залоги на руках", finActiveDepositsLabel), 1, 1);
    kpiGrid->addWidget(makeKpiCard("Завершённых операций", finCompletedCountLabel), 1, 2);
    mainLay->addLayout(kpiGrid);

    QHBoxLayout* chartsLay = new QHBoxLayout();
    chartsLay->setSpacing(12);

    QGroupBox* pieGroup = new QGroupBox("Структура выручки по категориям");
    QVBoxLayout* pieLay = new QVBoxLayout(pieGroup);
    pieLay->setContentsMargins(10, 12, 10, 10);
    finPieChart = new CategoryPieChartWidget();
    pieLay->addWidget(finPieChart);

    QGroupBox* monthlyGroup = new QGroupBox("Выручка по месяцам (Декабрь — Ноябрь)");
    QVBoxLayout* monthlyLay = new QVBoxLayout(monthlyGroup);
    monthlyLay->setContentsMargins(10, 12, 10, 10);
    finMonthlyChart = new MonthlyRevenueChartWidget();
    monthlyLay->addWidget(finMonthlyChart);

    chartsLay->addWidget(pieGroup, 1);
    chartsLay->addWidget(monthlyGroup, 1);
    mainLay->addLayout(chartsLay);

    QGroupBox* opsGroup = new QGroupBox("Финансовые операции по прокатам");
    QVBoxLayout* opsLay = new QVBoxLayout(opsGroup);
    opsLay->setContentsMargins(10, 12, 10, 10);

    finOperationsTable = new QTableWidget(0, 7);
    finOperationsTable->setHorizontalHeaderLabels({
        "Дата", "Инвентарь", "Категория", "Клиент", "Статус", "Залог (Br)", "Сумма (Br)"
    });
    auto* header = finOperationsTable->horizontalHeader();
    header->setStretchLastSection(false);
    header->setSectionResizeMode(QHeaderView::Stretch);
    header->setSectionResizeMode(0, QHeaderView::Fixed);
    header->setSectionResizeMode(2, QHeaderView::Interactive);
    header->setSectionResizeMode(4, QHeaderView::Fixed);
    header->setSectionResizeMode(5, QHeaderView::Fixed);
    header->setSectionResizeMode(6, QHeaderView::Fixed);
    finOperationsTable->setColumnWidth(0, 155); // Дата (с запасом под дату и время)
    finOperationsTable->setColumnWidth(2, 165); // Категория
    finOperationsTable->setColumnWidth(4, 130); // Статус ("Завершён" / "В прокате")
    finOperationsTable->setColumnWidth(5, 105); // Залог (Br)
    finOperationsTable->setColumnWidth(6, 110); // Сумма (Br)

    

    opsLay->addWidget(finOperationsTable);
    mainLay->addWidget(opsGroup);

    scrollArea->setWidget(contentWidget);
    outerLay->addWidget(scrollArea);

    connect(refreshFinBtn, &QPushButton::clicked, this, &MainWindow::refreshFinanceView);
    connect(comparePrevMonthBtn, &QPushButton::clicked, this, &MainWindow::onCompareWithPreviousMonth);
    connect(createReportFinBtn, &QPushButton::clicked, this, &MainWindow::onCreateReport);
    connect(createPdfReportBtn, &QPushButton::clicked, this, &MainWindow::onCreatePdfReport);
}
void MainWindow::onCreatePdfReport() {
    if (!rentalService) return;

    QString defaultName = QDir(QCoreApplication::applicationDirPath())
                              .filePath(QString("sportsEq_finance_%1.pdf")
                                            .arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")));
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Сохранить PDF-отчёт",
        defaultName,
        "PDF документы (*.pdf);;Все файлы (*)"
    );
    if (fileName.isEmpty()) return;

    try {
        PdfReportGenerator pdfGen;
        std::string savedPath = pdfGen.generateReport(
            rentalService->getEquipmentRepo(),
            rentalService->getRentalRepo(),
            rentalService->getLogger(),
            fileName.toStdString()
        );
        rentalService->recordSystemMessage("Сформирован PDF-отчёт: " + savedPath);
        refreshLogs();
        QMessageBox::information(
            this,
            "PDF-отчёт создан",
            QString("PDF-отчёт успешно сохранён:\n%1").arg(QString::fromStdString(savedPath))
        );
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Ошибка создания PDF-отчёта", e.what());
    }
}
void MainWindow::onWeatherCityChanged(int index) {
    if (!weatherService) return;
    const auto& cities = WeatherService::presetCities();
    if (index >= 0 && index < static_cast<int>(cities.size())) {
        weatherService->setCity(cities[static_cast<size_t>(index)]);
    }
}

void MainWindow::onWeatherModeChanged(int index) {
    if (!weatherService || !weatherModeCombo) return;
    int modeInt = weatherModeCombo->itemData(index).toInt();
    weatherService->setMode(static_cast<WeatherMode>(modeInt));
}

void MainWindow::onRefreshWeatherClicked() {
    if (weatherService) {
        weatherService->requestWeather();
    }
}

void MainWindow::onWeatherUpdated(const WeatherSnapshot& snapshot) {
    if (weatherSummaryLabel) {
        QString tempStr = snapshot.valid
            ? QString("%1°C, %2").arg(snapshot.temperatureC, 0, 'f', 1).arg(snapshot.conditionText)
            : snapshot.conditionText;
        weatherSummaryLabel->setText(QString("<b>%1:</b> %2").arg(snapshot.cityName.toHtmlEscaped(), tempStr.toHtmlEscaped()));
    }

    int id = getSelectedEquipmentId(tableWidget);
    auto item = (id > 0 && rentalService) ? rentalService->findEquipment(id) : nullptr;
    if (weatherFactorLabel) {
        if (item && weatherService) {
            PriceFactorInfo pf = weatherService->factorForCategory(QString::fromStdString(item->getCategoryName()));
            weatherFactorLabel->setText(QString("Фактор (%1): <b>%2</b><br><span style='font-weight:400;color:#475569;'>%3</span>")
                                          .arg(QString::fromStdString(item->getCategoryName()).toHtmlEscaped(),
                                               pf.badgeText.toHtmlEscaped(),
                                               pf.reasonText.toHtmlEscaped()));
        } else {
            weatherFactorLabel->setText("Выберите позицию для просмотра фактора");
        }
    }

    refreshRentalTable();
    updateSelectionActions();
}

void MainWindow::onWeatherError(const QString& errorMessage) {
    if (rentalService) {
        rentalService->recordSystemMessage(errorMessage.toStdString());
    }
}