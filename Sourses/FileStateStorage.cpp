#include "FileStateStorage.h"
//#include "FileIOException.h"
#include "Exceptions.h"
#include "WinterCategory.h"
#include "CyclingCategory.h"
#include "WaterCategory.h"
#include "AvailableState.h"
#include "RentedState.h"
#include <fstream>
#include <sstream>
#include <cstdio>
#include <cctype>
#include <cstdlib>

std::string FileStateStorage::escape(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '\t') out += "\\t";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else out += c;
    }
    return out;
}

std::string FileStateStorage::unescape(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char next = s[++i];
            if (next == '\\') out += '\\';
            else if (next == 't') out += '\t';
            else if (next == 'n') out += '\n';
            else if (next == 'r') out += '\r';
            else out += next;
        } else {
            out += s[i];
        }
    }
    return out;
}

static std::vector<std::string> splitByTab(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, '\t')) {
        parts.push_back(FileStateStorage::unescape(token));
    }
    return parts;
}

FileStateStorage::FileStateStorage(const std::string& path)
    : filePath(path) {}

bool FileStateStorage::exists() const {
    std::ifstream f(filePath, std::ios::in);
    return f.good();
}

void FileStateStorage::save(const IEquipmentRepository& equipmentRepo,
                            const IRentalRepository& rentalRepo) const {
    if (filePath.empty()) {
        throw FileIOException("Не задан путь к файлу состояния.");
    }

    std::string tmpPath = filePath + ".tmp";
    {
        std::ofstream out(tmpPath, std::ios::out | std::ios::trunc);
        if (!out.is_open()) {
            throw FileIOException("Не удалось открыть временный файл: " + tmpPath);
        }

        out << "SPORTS_EQ_SOLID_V1\n";
        out << "[EQUIPMENT]\n";
        for (const auto& item : equipmentRepo.getAll()) {
            if (!item) continue;
            std::string catType = "WINTER";
            std::string catExtra;

            if (auto w = std::dynamic_pointer_cast<WinterCategory>(item->getCategory())) {
                catType = "WINTER";
                catExtra = std::to_string(w->getSizeCm()) + "|" + escape(w->getTerrainType());
            } else if (auto c = std::dynamic_pointer_cast<CyclingCategory>(item->getCategory())) {
                catType = "CYCLING";
                catExtra = escape(c->getFrameMaterial()) + "|" + std::to_string(c->getWheelDiameterInch());
            } else if (auto wa = std::dynamic_pointer_cast<WaterCategory>(item->getCategory())) {
                catType = "WATER";
                catExtra = std::string(wa->hasLifeVest() ? "1" : "0") + "|" + std::to_string(wa->getMaxLoadKg());
            }

            out << "ITEM\t"
                << item->getId() << "\t"
                << escape(catType) << "\t"
                << escape(item->getManufacturer()) << "\t"
                << escape(item->getName()) << "\t"
                << item->getHourlyRate() << "\t"
                << item->getDeposit() << "\t"
                << catExtra << "\t"
                << (item->isRented() ? 1 : 0) << "\t"
                << escape(item->getCurrentClient().getFullName()) << "\t"
                << escape(item->getCurrentClient().getPhone()) << "\t"
                << escape(item->getCurrentClient().getEmail()) << "\t"
                << static_cast<long long>(item->getRentStartTime()) << "\t"
                << escape(item->getImagePath()) << "\t"
                << item->getCostPrice() << "\n";
        }

        out << "[CLIENTS]\n";
        for (const auto& kv : rentalRepo.getClientsMap()) {
            const Client& cl = kv.second;
            out << "CLIENT\t"
                << escape(cl.getFullName()) << "\t"
                << escape(cl.getPhone()) << "\t"
                << escape(cl.getEmail()) << "\n";
        }

        out << "[RENTALS]\n";
        for (const auto& r : rentalRepo.getAllRentals()) {
            out << "RENTAL\t"
                << r.getEquipmentId() << "\t"
                << escape(r.getEquipmentTitle()) << "\t"
                << escape(r.getClient().getFullName()) << "\t"
                << escape(r.getClient().getPhone()) << "\t"
                << escape(r.getClient().getEmail()) << "\t"
                << r.getTariff().getHourlyRate() << "\t"
                << r.getTariff().getDeposit() << "\t"
                << static_cast<long long>(r.getStartTimestamp()) << "\t"
                << static_cast<long long>(r.getEndTimestamp()) << "\t"
                << r.getHours() << "\t"
                << r.getTotalCost() << "\t"
                << (r.isCompleted() ? 1 : 0) << "\n";
        }

        out.flush();
        if (!out.good()) {
            out.close();
            std::remove(tmpPath.c_str());
            throw FileIOException("Ошибка записи в файл состояния.");
        }
    }

    std::remove(filePath.c_str());
    if (std::rename(tmpPath.c_str(), filePath.c_str()) != 0) {
        std::remove(tmpPath.c_str());
        throw FileIOException("Не удалось сохранить файл состояния: " + filePath);
    }
}

void FileStateStorage::load(IEquipmentRepository& equipmentRepo,
                            IRentalRepository& rentalRepo) const {
    if (filePath.empty()) {
        throw FileIOException("Не задан путь к файлу состояния.");
    }

    std::ifstream in(filePath, std::ios::in);
    if (!in.is_open()) {
        throw FileIOException("Не удалось открыть файл состояния: " + filePath);
    }

    std::vector<std::shared_ptr<SportEquipment>> loadedItems;
    std::map<std::string, Client> loadedClients;
    std::vector<Rental> loadedRentals;

    enum class Section { None, Equipment, Clients, Rentals };
    Section section = Section::None;
    std::string line;
    bool firstLine = true;

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (firstLine) {
            firstLine = false;
            if (line == "SPORTS_EQ_SOLID_V1") continue;
        }

        bool blank = true;
        for (char c : line) {
            if (!std::isspace(static_cast<unsigned char>(c))) {
                blank = false;
                break;
            }
        }
        if (blank) continue;

        if (line == "[EQUIPMENT]") { section = Section::Equipment; continue; }
        if (line == "[CLIENTS]")   { section = Section::Clients; continue; }
        if (line == "[RENTALS]")   { section = Section::Rentals; continue; }

        auto cols = splitByTab(line);
        if (section == Section::Equipment && cols.size() >= 13 && cols[0] == "ITEM") {
            int id = std::stoi(cols[1]);
            std::string catType = cols[2];
            std::string mfg = cols[3];
            std::string title = cols[4];
            double rate = std::stod(cols[5]);
            double dep = std::stod(cols[6]);
            std::string catExtra = cols[7];
            bool rented = (std::stoi(cols[8]) != 0);
            std::string cName = cols[9];
            std::string cPhone = cols[10];
            std::string cEmail = cols[11];
            std::time_t startTs = static_cast<std::time_t>(std::stoll(cols[12]));

            std::shared_ptr<EquipmentCategory> cat;
            auto sep = catExtra.find('|');
            std::string part1 = (sep == std::string::npos) ? catExtra : catExtra.substr(0, sep);
            std::string part2 = (sep == std::string::npos) ? "" : catExtra.substr(sep + 1);
            

            if (catType == "CYCLING") {
                int wheels = part2.empty() ? 29 : std::stoi(part2);
                cat = std::make_shared<CyclingCategory>(part1.empty() ? "Алюминий" : part1, wheels);
            } else if (catType == "WATER") {
                bool vest = (part1 == "1");
                int load = part2.empty() ? 120 : std::stoi(part2);
                cat = std::make_shared<WaterCategory>(vest, load);
            } else {
                int sz = part1.empty() ? 170 : std::stoi(part1);
                cat = std::make_shared<WinterCategory>(sz, part2.empty() ? "Трасса" : part2);
            }

            std::string imgPath = (cols.size() >= 14) ? cols[13] : "";
            double costPrice = (cols.size() >= 15 && !cols[14].empty()) ? std::stod(cols[14]) : 0.0;
            auto item = std::make_shared<SportEquipment>(id, mfg, title, Tariff(rate, dep), cat, imgPath, costPrice);
            if (rented && !cName.empty()) {
                Client cl(cName, cPhone, cEmail);
                item->setState(std::make_shared<RentedState>(cl, startTs));
                loadedClients[cName] = cl;
            } else {
                item->setState(std::make_shared<AvailableState>());
            }
            loadedItems.push_back(item);
        } else if (section == Section::Clients && cols.size() >= 4 && cols[0] == "CLIENT") {
            if (!cols[1].empty()) {
                loadedClients[cols[1]] = Client(cols[1], cols[2], cols[3]);
            }
        } else if (section == Section::Rentals && cols.size() >= 13 && cols[0] == "RENTAL") {
            int eqId = std::stoi(cols[1]);
            std::string eqTitle = cols[2];
            Client cl(cols[3], cols[4], cols[5]);
            Tariff tr(std::stod(cols[6]), std::stod(cols[7]));
            std::time_t sTs = static_cast<std::time_t>(std::stoll(cols[8]));
            std::time_t eTs = static_cast<std::time_t>(std::stoll(cols[9]));
            int hrs = std::stoi(cols[10]);
            double cost = std::stod(cols[11]);
            bool done = (std::stoi(cols[12]) != 0);

            loadedRentals.emplace_back(eqId, eqTitle, cl, tr, sTs, eTs, hrs, cost, done);
        }
    }

    if (in.bad()) {
        throw FileIOException("Ошибка чтения файла состояния: " + filePath);
    }

    equipmentRepo.replaceAll(loadedItems);
    rentalRepo.replaceData(loadedClients, loadedRentals);
}