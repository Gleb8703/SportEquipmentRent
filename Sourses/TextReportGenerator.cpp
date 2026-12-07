#include "TextReportGenerator.h"
//#include "FileIOException.h"
#include "Exceptions.h"
#include <fstream>
#include <iomanip>
#include <ctime>

std::string TextReportGenerator::currentTimestamp() {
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

std::string TextReportGenerator::generateReport(const IEquipmentRepository& equipmentRepo,
                                              const IRentalRepository& rentalRepo,
                                              const OperationLogger& logger,
                                              const std::string& outputFilePath) const {
    if (outputFilePath.empty()) {
        throw FileIOException("Не указан путь сохранения отчёта.");
    }

    std::ofstream out(outputFilePath, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        throw FileIOException("Не удалось создать файл отчёта: " + outputFilePath);
    }

    const auto& items = equipmentRepo.getAll();
    int total = static_cast<int>(items.size());
    int rented = 0;
    for (const auto& item : items) {
        if (item && item->isRented()) ++rented;
    }
    int freeCount = total - rented;

    out << "====================================================================\n";
    out << "          ОТЧЁТ ПО ПУНКТУ ПРОКАТА СПОРТИВНОГО ИНВЕНТАРЯ\n";
    out << "====================================================================\n";
    out << "Дата и время формирования: " << currentTimestamp() << "\n";
    out << "Всего позиций: " << total
        << " (свободно: " << freeCount << ", в прокате: " << rented << ")\n\n";

    out << "--- КАТАЛОГ И ТЕКУЩИЙ СТАТУС ---\n";
    out << std::left
        << std::setw(5) << "ID"
        << std::setw(20) << "Категория"
        << std::setw(16) << "Производитель"
        << std::setw(28) << "Наименование"
        << std::setw(11) << "Тариф/ч"
        << std::setw(11) << "Залог"
        << std::setw(13) << "Статус"
        << "Арендатор\n";
    out << "----------------------------------------------------------------------------------------------------\n";

    for (const auto& item : items) {
        out << std::left
            << std::setw(5) << item->getId()
            << std::setw(20) << item->getCategoryName()
            << std::setw(16) << item->getManufacturer()
            << std::setw(28) << item->getName()
            << std::setw(11) << std::fixed << std::setprecision(2) << item->getHourlyRate()
            << std::setw(11) << std::fixed << std::setprecision(2) << item->getDeposit()
            << std::setw(13) << item->getStatusLabel()
            << (item->isRented() ? item->getCurrentClient().getFullName() : "-") << "\n";
    }

    out << "\n--- КЛИЕНТЫ И ИСТОРИЯ ПРОКАТОВ ---\n";
    auto clientNames = rentalRepo.getKnownClientNames();
    if (clientNames.empty()) {
        out << "Записей по клиентам пока нет.\n";
    } else {
        for (const auto& cName : clientNames) {
            Client cl = rentalRepo.findClient(cName);
            auto hist = rentalRepo.getClientHistory(cName);
            double sum = 0.0;
            for (const auto& r : hist) sum += r.totalCost;

            out << "\nКлиент: " << cName
                << " | Тел.: " << (cl.getPhone().empty() ? "-" : cl.getPhone())
                << " | Email: " << (cl.getEmail().empty() ? "-" : cl.getEmail())
                << " | Прокатов: " << hist.size()
                << " | Сумма: " << std::fixed << std::setprecision(2) << sum << " Br\n";

            for (const auto& r : hist) {
                out << "   * #" << r.getEquipmentId() << " " << r.getEquipmentTitle()
                    << " | С " << r.getFormattedStart() << " по " << r.getFormattedEnd()
                    << " | " << r.getHours() << " ч. | "
                    << std::fixed << std::setprecision(2) << r.getTotalCost() << " Br"
                    << (r.isCompleted() ? " [Завершён]" : " [Активен]") << "\n";
            }
        }
    }

    out << "\n--- ЖУРНАЛ ОПЕРАЦИЙ ---\n";
    const auto& logs = logger.getEntries();
    if (logs.empty()) {
        out << "Событий не зафиксировано.\n";
    } else {
        for (const auto& entry : logs) {
            out << "[" << entry.first << "] " << entry.second << "\n";
        }
    }

    out.flush();
    if (!out.good()) {
        throw FileIOException("Ошибка записи отчёта в файл: " + outputFilePath);
    }

    return outputFilePath;
}