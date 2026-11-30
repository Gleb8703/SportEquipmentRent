#include "FileManager.h"
#include "RentalManager.h"
#include "Exceptions.h"
#include <fstream>
#include <sstream>
#include <cstdio>
#include <iomanip>
#include <ctime>
#include <cctype>
#include <QDateTime>

std::string FileManager::currentTimestampStr() {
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

std::string FileManager::sanitizeTab(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '\t') out += ' ';
        else if (c == '\r' || c == '\n') out += ' ';
        else out += c;
    }
    return out;
}

FileManager::FileManager(const std::string& statePath, const std::string& logPath)
    : stateFilePath(statePath), logFilePath(logPath) {}

bool FileManager::stateFileExists() const {
    std::ifstream f(stateFilePath, std::ios::in);
    return f.good();
}

void FileManager::saveState(const PersistedState& state) const {
    if (stateFilePath.empty()) {
        throw FileIOException("Не указан путь к файлу состояния.");
    }

    std::string tmpPath = stateFilePath + ".tmp";
    {
        std::ofstream out(tmpPath, std::ios::out | std::ios::trunc);
        if (!out.is_open()) {
            throw FileIOException("Не удалось открыть временный файл состояния: " + tmpPath);
        }

        out << "SPORTS_EQ_STATE_V1\n";

        out << "[INVENTORY]\n";
        for (const auto& item : state.inventory) {
            if (item) {
                out << *item;
            }
        }

        out << "[CLIENTS]\n";
        for (const auto& kv : state.clientsDirectory) {
            const ClientInfo& ci = kv.second;
            out << "CLIENT\t"
                << escapeField(sanitizeTab(ci.name)) << "\t"
                << escapeField(sanitizeTab(ci.phone)) << "\t"
                << escapeField(sanitizeTab(ci.email)) << "\n";
        }

        out << "[RECORDS]\n";
        for (const auto& r : state.timelineRecords) {
            out << "RECORD\t"
                << r.equipmentId << "\t"
                << escapeField(sanitizeTab(r.equipmentTitle)) << "\t"
                << escapeField(sanitizeTab(r.clientName)) << "\t"
                << escapeField(sanitizeTab(r.clientPhone)) << "\t"
                << escapeField(sanitizeTab(r.clientEmail)) << "\t"
                << static_cast<long long>(r.startTimestamp) << "\t"
                << static_cast<long long>(r.endTimestamp) << "\t"
                << escapeField(sanitizeTab(r.startTimeStr)) << "\t"
                << escapeField(sanitizeTab(r.endTimeStr)) << "\t"
                << r.hours << "\t"
                << r.deposit << "\t"
                << r.rentalCost << "\t"
                << (r.completed ? 1 : 0) << "\n";
        }

        out.flush();
        if (!out.good()) {
            out.close();
            std::remove(tmpPath.c_str());
            throw FileIOException("Ошибка записи файла состояния.");
        }
    }

    std::remove(stateFilePath.c_str());
    if (std::rename(tmpPath.c_str(), stateFilePath.c_str()) != 0) {
        std::remove(tmpPath.c_str());
        throw FileIOException("Не удалось заменить файл состояния: " + stateFilePath);
    }
}

static std::vector<std::string> splitTabs(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string cell;
    while (std::getline(ss, cell, '\t')) {
        parts.push_back(unescapeField(cell));
    }
    return parts;
}

PersistedState FileManager::loadState() const {
    if (stateFilePath.empty()) {
        throw FileIOException("Не указан путь к файлу состояния.");
    }

    std::ifstream in(stateFilePath, std::ios::in);
    if (!in.is_open()) {
        throw FileIOException("Не удалось открыть файл состояния: " + stateFilePath);
    }

    PersistedState result;
    std::map<int, std::shared_ptr<SportEquipment>> seenIds;

    enum class Section { None, Inventory, Clients, Records };
    Section section = Section::None;

    std::string line;
    bool firstLine = true;

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (firstLine) {
            firstLine = false;
            if (line == "SPORTS_EQ_STATE_V1") {
                continue;
            }
        }

        bool onlySpaces = true;
        for (char c : line) {
            if (!std::isspace(static_cast<unsigned char>(c))) {
                onlySpaces = false;
                break;
            }
        }
        if (onlySpaces) continue;

        if (line == "[INVENTORY]") {
            section = Section::Inventory;
            continue;
        } else if (line == "[CLIENTS]") {
            section = Section::Clients;
            continue;
        } else if (line == "[RECORDS]") {
            section = Section::Records;
            continue;
        }

        if (section == Section::Inventory) {
            std::istringstream itemStream(line + "\n");
            std::shared_ptr<SportEquipment> eq;
            itemStream >> eq;
            if (eq) {
                if (seenIds.find(eq->getId()) != seenIds.end()) {
                    throw FileIOException("Дублирующийся ID инвентаря в файле состояния: " + std::to_string(eq->getId()));
                }
                seenIds[eq->getId()] = eq;
                result.inventory.push_back(eq);
                if (eq->getIsRented()) {
                    result.clientsDirectory[eq->getRenterName()] = ClientInfo{
                        eq->getRenterName(),
                        eq->getRenterPhone(),
                        eq->getRenterEmail()
                    };
                }
            }
        } else if (section == Section::Clients) {
            auto cells = splitTabs(line);
            if (cells.size() >= 4 && cells[0] == "CLIENT") {
                ClientInfo ci{cells[1], cells[2], cells[3]};
                if (!ci.name.empty()) {
                    result.clientsDirectory[ci.name] = ci;
                }
            }
        } else if (section == Section::Records) {
            auto cells = splitTabs(line);
            if (cells.size() >= 14 && cells[0] == "RECORD") {
                try {
                    RentalRecord rec;
                    rec.equipmentId = std::stoi(cells[1]);
                    rec.equipmentTitle = cells[2];
                    rec.clientName = cells[3];
                    rec.clientPhone = cells[4];
                    rec.clientEmail = cells[5];
                    rec.startTimestamp = static_cast<std::time_t>(std::stoll(cells[6]));
                    rec.endTimestamp = static_cast<std::time_t>(std::stoll(cells[7]));
                    rec.startTimeStr = cells[8];
                    rec.endTimeStr = cells[9];
                    rec.hours = std::stoi(cells[10]);
                    rec.deposit = std::stod(cells[11]);
                    rec.rentalCost = std::stod(cells[12]);
                    rec.completed = (std::stoi(cells[13]) != 0);

                    result.timelineRecords.push_back(rec);
                    if (!rec.clientName.empty()) {
                        result.clientHistory[rec.clientName].push_back(rec);
                        if (result.clientsDirectory.find(rec.clientName) == result.clientsDirectory.end()) {
                            result.clientsDirectory[rec.clientName] = ClientInfo{
                                rec.clientName, rec.clientPhone, rec.clientEmail
                            };
                        }
                    }
                } catch (const std::exception&) {
                    throw FileIOException("Ошибка чтения записи истории в файле состояния.");
                }
            }
        }
    }

    if (in.bad()) {
        throw FileIOException("Ошибка чтения файла состояния: " + stateFilePath);
    }

    return result;
}

void FileManager::appendLog(const QString& message) const {
    if (logFilePath.empty()) return;
    std::ofstream out(logFilePath, std::ios::out | std::ios::app);
    if (!out.is_open()) return;
    out << "[" << currentTimestampStr() << "] " << message.toStdString() << "\n";
}

std::string FileManager::generateTextReport(const RentalManager& manager,
                                            const std::string& outputFilePath) const {
    std::string targetPath = outputFilePath;
    if (targetPath.empty()) {
        QString stamp = QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss");
        targetPath = QString("sportsEq_report_%1.txt").arg(stamp).toStdString();
    }

    std::ofstream out(targetPath, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        throw FileIOException("Не удалось создать файл отчёта: " + targetPath);
    }

    const auto& items = manager.getAll();
    int totalCount = static_cast<int>(items.size());
    int rentedCount = manager.getRentedCount();
    int freeCount = totalCount - rentedCount;

    out << "====================================================================\n";
    out << "          ОТЧЁТ ПО ПУНКТУ ПРОКАТА СПОРТИВНОГО ИНВЕНТАРЯ\n";
    out << "====================================================================\n";
    out << "Дата и время формирования: " << currentTimestampStr() << "\n";
    out << "Всего позиций в каталоге: " << totalCount
        << " (свободно: " << freeCount << ", в прокате: " << rentedCount << ")\n\n";

    out << "--- КАТАЛОГ И ТЕКУЩИЙ СТАТУС ИНВЕНТАРЯ ---\n";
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
            << std::setw(20) << item->getCategory()
            << std::setw(16) << item->getManufacturer()
            << std::setw(28) << item->getName()
            << std::setw(11) << std::fixed << std::setprecision(2) << item->getHourlyRate()
            << std::setw(11) << std::fixed << std::setprecision(2) << item->getDeposit()
            << std::setw(13) << (item->getIsRented() ? "В прокате" : "Свободен")
            << (item->getIsRented() ? item->getRenterName() : "-") << "\n";
    }

    const auto& clients = manager.getKnownClients();
    out << "\n--- КЛИЕНТЫ И ИСТОРИЯ ПРОКАТОВ ---\n";
    if (clients.empty()) {
        out << "Записей по клиентам пока нет.\n";
    } else {
        for (const auto& cName : clients) {
            ClientInfo info = manager.getClientInfo(cName);
            auto history = manager.getClientHistory(cName);
            double totalSum = 0.0;
            for (const auto& r : history) totalSum += r.rentalCost;

            out << "\nКлиент: " << cName
                << " | Тел.: " << (info.phone.empty() ? "-" : info.phone)
                << " | Email: " << (info.email.empty() ? "-" : info.email)
                << " | Прокатов: " << history.size()
                << " | Сумма: " << std::fixed << std::setprecision(2) << totalSum << " руб.\n";

            for (const auto& r : history) {
                out << "   * #" << r.equipmentId << " " << r.equipmentTitle
                    << " | С " << r.startTimeStr << " по " << r.endTimeStr
                    << " | " << r.hours << " ч. | "
                    << std::fixed << std::setprecision(2) << r.rentalCost << " руб."
                    << (r.completed ? " [Завершён]" : " [Активен]") << "\n";
            }
        }
    }

    const auto& logs = manager.getLogger().getRecords();
    out << "\n--- ЖУРНАЛ ОПЕРАЦИЙ ---\n";
    if (logs.empty()) {
        out << "Событий не зафиксировано.\n";
    } else {
        for (const auto& entry : logs) {
            out << "[" << entry.first.toStdString() << "] " << entry.second.toStdString() << "\n";
        }
    }

    out.flush();
    if (!out.good()) {
        throw FileIOException("Ошибка записи отчёта в файл: " + targetPath);
    }

    appendLog(QString("Сформирован текстовый отчёт: %1").arg(QString::fromStdString(targetPath)));
    return targetPath;
}