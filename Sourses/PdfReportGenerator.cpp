#include "PdfReportGenerator.h"
#include "Exceptions.h"

#include <QPdfWriter>
#include <QTextDocument>
#include <QPageSize>
#include <QPageLayout>
#include <QMarginsF>
#include <QFont>
#include <QString>
#include <QFileInfo>
#include <QDir>

#include <ctime>
#include <cmath>
#include <map>

std::string PdfReportGenerator::currentTimestamp() {
    std::time_t now = std::time(nullptr);
    std::tm tmBuf{};
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&tmBuf, &now);
#else
    localtime_r(&now, &tmBuf);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tmBuf);
    return std::string(buf);
}

std::string PdfReportGenerator::generateReport(const IEquipmentRepository& equipmentRepo,
                                             const IRentalRepository& rentalRepo,
                                             const OperationLogger& logger,
                                             const std::string& outputFilePath) const {
    if (outputFilePath.empty()) {
        throw FileIOException("Не указан путь сохранения PDF-отчёта.");
    }

    QString qPath = QString::fromStdString(outputFilePath);
    QFileInfo fileInfo(qPath);
    QDir dir = fileInfo.dir();
    if (!dir.exists() && !dir.mkpath(".")) {
        throw FileIOException("Не удалось создать директорию для отчёта: " + outputFilePath);
    }

    QPdfWriter writer(qPath);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageMargins(QMarginsF(10, 10, 10, 10), QPageLayout::Millimeter);
    writer.setResolution(150);

    QTextDocument doc;
    doc.setDefaultFont(QFont("Times New Roman", 14));
    doc.setPageSize(QSizeF(writer.width(), writer.height()));

    const auto& items = equipmentRepo.getAll();
    const auto& rentals = rentalRepo.getAllRentals();

    double completedRevenue = 0.0;
    double activeRevenue = 0.0;
    double activeDeposits = 0.0;
    double totalCostPrice = 0.0;

    std::map<std::string, double> categoryCost;
    std::map<std::string, double> categoryRevenue;

    for (const auto& item : items) {
        if (!item) continue;
        std::string cat = item->getCategoryName();
        totalCostPrice += item->getCostPrice();
        categoryCost[cat] += item->getCostPrice();
        if (item->isRented()) {
            activeDeposits += item->getDeposit();
        }
    }

    for (const auto& r : rentals) {
        if (r.isCompleted()) {
            completedRevenue += r.getTotalCost();
            for (const auto& item : items) {
                if (item && item->getId() == r.getEquipmentId()) {
                    categoryRevenue[item->getCategoryName()] += r.getTotalCost();
                    break;
                }
            }
        } else {
            activeRevenue += r.getTotalCost();
        }
    }

    double grossProfit = completedRevenue - totalCostPrice;
    double netResult = grossProfit;

    QString generatedAt = QString::fromStdString(currentTimestamp()).toHtmlEscaped();

    // TODO: При необходимости подставь реальные значения реквизитов организации
    QString orgName = "Пункт проката спортивного инвентаря";
    QString innText = "—";
    QString activityText = "Прокат спортивного инвентаря и оборудования";
    QString legalFormText = "Пункт проката / Частная";
    QString unitText = "Br (белорусские рубли)";
    QString addressText = "—";

    // TODO: Дополни строки категорий/показателей при необходимости
    QString categoryRowsHtml;
    int lineCode = 2111;
    for (const auto& kv : categoryCost) {
        QString catName = QString::fromStdString(kv.first).toHtmlEscaped();
        double revVal = categoryRevenue[kv.first];
        double costVal = kv.second;
        double diffVal = revVal - costVal;
        categoryRowsHtml += QString(
            "<tr>"
            "<td></td>"
            "<td class='ind'>%1</td>"
            "<td class='center'>%2</td>"
            "<td class='num'>%3</td>"
            "<td class='num'>(%4)</td>"
            "<td class='num'>%5</td>"
            "</tr>"
        )
            .arg(catName)
            .arg(lineCode++)
            .arg(revVal, 0, 'f', 2)
            .arg(costVal, 0, 'f', 2)
            .arg(diffVal, 0, 'f', 2);
    }

    QString html = QString(R"(
        <html>
        <head>
            <style>
                body {
                    font-family: "Times New Roman", Times, serif;
                    font-size: 14pt;
                    color: #000000;
                }
                .title {
                    text-align: center;
                    font-size: 17pt;
                    font-weight: bold;
                    margin-bottom: 12px;
                }
                .header-table {
                    width: 100%;
                    border-collapse: collapse;
                    margin-bottom: 14px;
                }
                .header-table td {
                    border: none;
                    padding: 4px 4px;
                    font-size: 14pt;
                    vertical-align: bottom;
                }
                .line-val {
                    border-bottom: 1px solid #000000;
                    font-weight: bold;
                    padding: 1px 6px;
                }
                .code-box {
                    border: 2px solid #000000;
                    padding: 4px 8px;
                    font-weight: bold;
                    text-align: center;
                    font-size: 14pt;
                }
                .report-table {
                    width: 100%;
                    border-collapse: collapse;
                }
                .report-table th, .report-table td {
                    border: 1px solid #000000;
                    padding: 7px 8px;
                    font-size: 14pt;
                }
                .report-table th {
                    font-weight: bold;
                    text-align: center;
                    background-color: #f1f5f9;
                    padding: 8px 6px;
                }
                .num {
                    text-align: right;
                    white-space: nowrap;
                }
                .center {
                    text-align: center;
                }
                .ind {
                    padding-left: 20px;
                }
                .total-row td {
                    font-weight: bold;
                    background-color: #f8fafc;
                    padding: 8px 8px;
                }
            </style>
        </head>
        <body>
            <div class="title">ОТЧЁТ О ФИНАНСОВЫХ РЕЗУЛЬТАТАХ И ЗАТРАТАХ<br/>на %1</div>

            <table class="header-table">
                <tr>
                    <td width="30%">Организация</td>
                    <td width="42%" class="line-val">%2</td>
                    <td width="15%" align="right">Форма</td>
                    <td width="13%" class="code-box">0710002</td>
                </tr>
                <tr>
                    <td>Идентификационный номер налогоплательщика</td>
                    <td class="line-val">%3</td>
                    <td align="right">Залоги, Br</td>
                    <td class="code-box">%4</td>
                </tr>
                <tr>
                    <td>Вид экономической деятельности</td>
                    <td class="line-val">%5</td>
                    <td align="right">План, Br</td>
                    <td class="code-box">%6</td>
                </tr>
                <tr>
                    <td>Организационно-правовая форма / форма собственности</td>
                    <td class="line-val">%7</td>
                    <td align="right">Событий</td>
                    <td class="code-box">%8</td>
                </tr>
                <tr>
                    <td>Единица измерения</td>
                    <td class="line-val">%9</td>
                    <td></td>
                    <td></td>
                </tr>
                <tr>
                    <td>Местонахождение (адрес)</td>
                    <td class="line-val">%10</td>
                    <td></td>
                    <td></td>
                </tr>
            </table>

            <table class="report-table">
                <thead>
                    <tr>
                        <th width="11%">Пояснения</th>
                        <th width="41%">Наименование показателя</th>
                        <th width="11%">Код строки</th>
                        <th width="12%">Выручка</th>
                        <th width="13%">Затраты (себест.)</th>
                        <th width="12%">Финанс. рез.</th>
                    </tr>
                    <tr>
                        <th>1</th>
                        <th>2</th>
                        <th>3</th>
                        <th>4</th>
                        <th>5</th>
                        <th>6</th>
                    </tr>
                </thead>
                <tbody>
                    <tr>
                        <td class="center">п. 1</td>
                        <td>Выручка (завершённые прокаты)</td>
                        <td class="center">2110</td>
                        <td class="num">%11</td>
                        <td class="num">0.00</td>
                        <td class="num">%11</td>
                    </tr>
                    <tr>
                        <td class="center">п. 2</td>
                        <td>Затраты на приобретение инвентаря (себестоимость)</td>
                        <td class="center">2120</td>
                        <td class="num">0.00</td>
                        <td class="num">(%12)</td>
                        <td class="num">(%12)</td>
                    </tr>
                    <tr class="total-row">
                        <td class="center"></td>
                        <td>Валовая прибыль (убыток)</td>
                        <td class="center">2100</td>
                        <td class="num">%11</td>
                        <td class="num">(%12)</td>
                        <td class="num">%13</td>
                    </tr>
                    %14
                    <tr class="total-row">
                        <td class="center"></td>
                        <td>Чистая прибыль (убыток)</td>
                        <td class="center">2400</td>
                        <td class="num">%11</td>
                        <td class="num">(%12)</td>
                        <td class="num">%15</td>
                    </tr>
                </tbody>
            </table>
        </body>
        </html>
    )")
        .arg(generatedAt)
        .arg(orgName.toHtmlEscaped())
        .arg(innText.toHtmlEscaped())
        .arg(activeDeposits, 0, 'f', 2)
        .arg(activityText.toHtmlEscaped())
        .arg(activeRevenue, 0, 'f', 2)
        .arg(legalFormText.toHtmlEscaped())
        .arg(static_cast<int>(logger.getEntries().size()))
        .arg(unitText.toHtmlEscaped())
        .arg(addressText.toHtmlEscaped())
        .arg(completedRevenue, 0, 'f', 2)
        .arg(totalCostPrice, 0, 'f', 2)
        .arg(grossProfit, 0, 'f', 2)
        .arg(categoryRowsHtml)
        .arg(netResult, 0, 'f', 2);

    doc.setHtml(html);
    doc.print(&writer);

    return outputFilePath;
}