#include "SportEquipment.h"
#include <sstream>
#include <iomanip>
#include <vector>
#include <algorithm>
#include <cctype>

std::string escapeField(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (char c : raw) {
        if (c == '\\') out += "\\\\";
        else if (c == ';') out += "\\;";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') continue;
        else out += c;
    }
    return out;
}

std::string unescapeField(const std::string& escaped) {
    std::string out;
    out.reserve(escaped.size());
    for (size_t i = 0; i < escaped.size(); ++i) {
        if (escaped[i] == '\\' && i + 1 < escaped.size()) {
            char next = escaped[i + 1];
            if (next == '\\') out += '\\';
            else if (next == ';') out += ';';
            else if (next == 'n') out += '\n';
            else out += next;
            ++i;
        } else {
            out += escaped[i];
        }
    }
    return out;
}

static std::vector<std::string> splitEscapedLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '\\' && i + 1 < line.size()) {
            current.push_back(line[i]);
            current.push_back(line[i + 1]);
            ++i;
        } else if (line[i] == ';') {
            fields.push_back(unescapeField(current));
            current.clear();
        } else {
            current.push_back(line[i]);
        }
    }
    fields.push_back(unescapeField(current));
    return fields;
}

static std::string trimAscii(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(start, end - start);
}

SportEquipment::SportEquipment(int id, const std::string& manufacturer, const std::string& name,
                               double rate, double depositAmount,
                               bool rented, const std::string& renter, std::time_t startTime,
                               const std::string& phone, const std::string& email)
    : id(id), manufacturer(manufacturer), name(name), hourlyRate(rate), deposit(depositAmount),
      isRented(rented), renterName(renter),
      renterPhone(phone.empty() ? "-" : phone),
      renterEmail(email.empty() ? "-" : email),
      rentStartTime(startTime) {
    if (id <= 0) {
        throw InvalidDataException("ID инвентаря должен быть положительным числом.");
    }
    if (manufacturer.empty()) {
        throw InvalidDataException("Компания-производитель не может быть пустой.");
    }
    if (name.empty()) {
        throw InvalidDataException("Наименование инвентаря не может быть пустым.");
    }
    if (rate <= 0.0) {
        throw InvalidDataException("Стоимость аренды в час должна быть больше нуля.");
    }
    if (depositAmount < 0.0) {
        throw InvalidDataException("Сумма залога не может быть отрицательной.");
    }
    if (isRented && (renterName.empty() || renterName == "-")) {
        throw InvalidDataException("Для выданного инвентаря должен быть указан арендатор.");
    }
    if (!isRented) {
        renterName = "-";
        renterPhone = "-";
        renterEmail = "-";
        rentStartTime = 0;
    } else if (rentStartTime == 0) {
        rentStartTime = std::time(nullptr);
    }
}

void SportEquipment::setManufacturer(const std::string& value) {
    std::string trimmed = trimAscii(value);
    if (trimmed.empty()) {
        throw InvalidDataException("Компания-производитель не может быть пустой.");
    }
    manufacturer = trimmed;
}

void SportEquipment::setName(const std::string& value) {
    std::string trimmed = trimAscii(value);
    if (trimmed.empty()) {
        throw InvalidDataException("Наименование инвентаря не может быть пустым.");
    }
    name = trimmed;
}

void SportEquipment::setHourlyRate(double rate) {
    if (rate <= 0.0) {
        throw InvalidDataException("Стоимость аренды в час должна быть больше нуля.");
    }
    hourlyRate = rate;
}

void SportEquipment::setDeposit(double depositAmount) {
    if (depositAmount < 0.0) {
        throw InvalidDataException("Сумма залога не может быть отрицательной.");
    }
    deposit = depositAmount;
}

std::string SportEquipment::getFormattedRentStart() const {
    if (!isRented || rentStartTime == 0) return "-";
    std::tm tmBuf{};
#if defined(_WIN32) || defined(_WIN64)
    localtime_s(&tmBuf, &rentStartTime);
#else
    localtime_r(&rentStartTime, &tmBuf);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%d.%m.%Y %H:%M", &tmBuf);
    return std::string(buf);
}

void SportEquipment::rentOut(const std::string& client, const std::string& phone,
                             const std::string& email, std::time_t startTime) {
    if (isRented) {
        throw RentalStateException("Инвентарь уже находится в прокате у клиента: " + renterName);
    }
    if (client.empty() || client == "-") {
        throw InvalidDataException("Необходимо указать ФИО арендатора.");
    }
    if (phone.empty() || phone == "-") {
        throw InvalidDataException("Необходимо указать номер телефона арендатора.");
    }
    if (email.empty() || email == "-") {
        throw InvalidDataException("Необходимо указать электронную почту арендатора.");
    }
    isRented = true;
    renterName = client;
    renterPhone = phone;
    renterEmail = email;
    rentStartTime = (startTime > 0) ? startTime : std::time(nullptr);
}

void SportEquipment::returnItem() {
    if (!isRented) {
        throw RentalStateException("Инвентарь не числится в прокате.");
    }
    isRented = false;
    renterName = "-";
    renterPhone = "-";
    renterEmail = "-";
    rentStartTime = 0;
}

std::string SportEquipment::getFullDescription() const {
    std::ostringstream oss;
    oss << "[" << id << "] " << manufacturer << " " << name << " (" << getCategory() << ") - "
        << std::fixed << std::setprecision(2) << hourlyRate << " руб/ч, залог "
        << deposit << " руб | " << getSpecificInfo();
    return oss.str();
}

bool SportEquipment::operator==(const SportEquipment& other) const {
    return this->id == other.id;
}

bool SportEquipment::operator<(const SportEquipment& other) const {
    return this->hourlyRate < other.hourlyRate;
}

std::ostream& operator<<(std::ostream& os, const SportEquipment& item) {
    item.serialize(os);
    return os;
}

std::istream& operator>>(std::istream& is, std::shared_ptr<SportEquipment>& item) {
    item = nullptr;
    std::string line;
    while (std::getline(is, line)) {
        bool onlySpaces = true;
        for (char c : line) {
            if (!std::isspace(static_cast<unsigned char>(c))) {
                onlySpaces = false;
                break;
            }
        }
        if (onlySpaces) continue;

        auto fields = splitEscapedLine(line);
        if (fields.size() != 12 && fields.size() != 9) {
            throw FileIOException("Некорректное количество полей в строке базы.");
        }

        const std::string& type = fields[0];
        int id = 0;
        std::string manufacturer;
        std::string name;
        double rate = 0.0;
        double dep = 0.0;
        int rentedInt = 0;
        std::string renter;
        std::string phone = "-";
        std::string email = "-";
        long long startTs = 0;
        std::string specific;

        try {
            if (fields.size() == 12) {
                id = std::stoi(fields[1]);
                manufacturer = fields[2];
                name = fields[3];
                rate = std::stod(fields[4]);
                dep = std::stod(fields[5]);
                rentedInt = std::stoi(fields[6]);
                renter = fields[7];
                phone = fields[8];
                email = fields[9];
                startTs = std::stoll(fields[10]);
                specific = fields[11];
            } else {
                id = std::stoi(fields[1]);
                manufacturer = "Не указан";
                name = fields[2];
                rate = std::stod(fields[3]);
                dep = std::stod(fields[4]);
                rentedInt = std::stoi(fields[5]);
                renter = fields[6];
                startTs = std::stoll(fields[7]);
                specific = fields[8];
            }
        } catch (const std::exception&) {
            throw FileIOException("Ошибка парсинга числовых полей в строке базы.");
        }

        if (rentedInt != 0 && rentedInt != 1) {
            throw FileIOException("Некорректный флаг статуса аренды (ожидается 0 или 1).");
        }

        bool rented = (rentedInt == 1);
        std::time_t startTime = static_cast<std::time_t>(startTs);

        if (type == "WINTER") {
            int sizeCm = 0;
            try {
                sizeCm = std::stoi(specific);
            } catch (const std::exception&) {
                throw FileIOException("Некорректная ростовка зимнего инвентаря.");
            }
            item = std::make_shared<WinterEquipment>(id, manufacturer, name, rate, dep, sizeCm, rented, renter, startTime, phone, email);
        } else if (type == "CYCLING") {
            item = std::make_shared<CyclingEquipment>(id, manufacturer, name, rate, dep, specific, rented, renter, startTime, phone, email);
        } else if (type == "WATER") {
            if (specific != "0" && specific != "1") {
                throw FileIOException("Некорректный признак спасательного жилета.");
            }
            item = std::make_shared<WaterEquipment>(id, manufacturer, name, rate, dep, (specific == "1"), rented, renter, startTime, phone, email);
        } else {
            throw FileIOException("Неизвестный тип инвентаря в файле: " + type);
        }
        return is;
    }
    return is;
}

WinterEquipment::WinterEquipment(int id, const std::string& manufacturer, const std::string& name,
                                 double rate, double depositAmount, int sizeCm,
                                 bool rented, const std::string& renter, std::time_t startTime,
                                 const std::string& phone, const std::string& email)
    : SportEquipment(id, manufacturer, name, rate, depositAmount, rented, renter, startTime, phone, email),
      sizeCm(sizeCm) {
    setSizeCm(sizeCm);
}

void WinterEquipment::setSizeCm(int value) {
    if (value < 50 || value > 250) {
        throw InvalidDataException("Некорректная ростовка зимнего инвентаря (допустимо 50-250 см).");
    }
    sizeCm = value;
}

std::string WinterEquipment::getSpecificInfo() const {
    return "Ростовка: " + std::to_string(sizeCm) + " см";
}

void WinterEquipment::applySpecificFromString(const std::string& value) {
    std::string cleaned;
    for (char c : value) {
        if (std::isdigit(static_cast<unsigned char>(c))) {
            cleaned.push_back(c);
        }
    }
    if (cleaned.empty()) {
        throw InvalidDataException("Укажите числовую ростовку в см (50..250).");
    }
    try {
        int val = std::stoi(cleaned);
        setSizeCm(val);
    } catch (const std::exception&) {
        throw InvalidDataException("Некорректное значение ростовки (50..250 см).");
    }
}

double WinterEquipment::calculateRentalCost(int hours) const {
    if (hours <= 0) throw InvalidDataException("Количество часов должно быть больше нуля.");
    double total = hourlyRate * hours;
    return (hours >= 5) ? total * 0.85 : total;
}

void WinterEquipment::serialize(std::ostream& os) const {
    os << "WINTER;" << id << ";" << escapeField(manufacturer) << ";" << escapeField(name) << ";"
       << hourlyRate << ";" << deposit << ";"
       << (isRented ? "1" : "0") << ";" << escapeField(renterName) << ";"
       << escapeField(renterPhone) << ";" << escapeField(renterEmail) << ";"
       << static_cast<long long>(rentStartTime) << ";" << sizeCm << "\n";
}

CyclingEquipment::CyclingEquipment(int id, const std::string& manufacturer, const std::string& name,
                                   double rate, double depositAmount, const std::string& material,
                                   bool rented, const std::string& renter, std::time_t startTime,
                                   const std::string& phone, const std::string& email)
    : SportEquipment(id, manufacturer, name, rate, depositAmount, rented, renter, startTime, phone, email),
      frameMaterial(material) {
    setFrameMaterial(material);
}

void CyclingEquipment::setFrameMaterial(const std::string& material) {
    std::string trimmed = trimAscii(material);
    if (trimmed.empty()) {
        throw InvalidDataException("Не указан материал рамы.");
    }
    frameMaterial = trimmed;
}

std::string CyclingEquipment::getSpecificInfo() const {
    return "Рама: " + frameMaterial;
}

void CyclingEquipment::applySpecificFromString(const std::string& value) {
    std::string trimmed = trimAscii(value);
    const std::string prefix = "Рама:";
    if (trimmed.rfind(prefix, 0) == 0) {
        trimmed = trimAscii(trimmed.substr(prefix.size()));
    }
    setFrameMaterial(trimmed);
}

double CyclingEquipment::calculateRentalCost(int hours) const {
    if (hours <= 0) throw InvalidDataException("Количество часов должно быть больше нуля.");
    double total = hourlyRate * hours;
    return (hours >= 3) ? total * 0.90 : total;
}

void CyclingEquipment::serialize(std::ostream& os) const {
    os << "CYCLING;" << id << ";" << escapeField(manufacturer) << ";" << escapeField(name) << ";"
       << hourlyRate << ";" << deposit << ";"
       << (isRented ? "1" : "0") << ";" << escapeField(renterName) << ";"
       << escapeField(renterPhone) << ";" << escapeField(renterEmail) << ";"
       << static_cast<long long>(rentStartTime) << ";" << escapeField(frameMaterial) << "\n";
}

WaterEquipment::WaterEquipment(int id, const std::string& manufacturer, const std::string& name,
                               double rate, double depositAmount, bool hasJacket,
                               bool rented, const std::string& renter, std::time_t startTime,
                               const std::string& phone, const std::string& email)
    : SportEquipment(id, manufacturer, name, rate, depositAmount, rented, renter, startTime, phone, email),
      includesLifeJacket(hasJacket) {}

std::string WaterEquipment::getSpecificInfo() const {
    return includesLifeJacket ? "Спасжилет в комплекте" : "Без спасжилета";
}

void WaterEquipment::applySpecificFromString(const std::string& value) {
    std::string lower;
    for (char c : value) {
        lower.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    if (lower.find("без") != std::string::npos || lower == "0" || lower == "нет" || lower == "false") {
        includesLifeJacket = false;
        return;
    }
    if (lower.find("спасжилет") != std::string::npos || lower == "1" || lower == "да" || lower == "true") {
        includesLifeJacket = true;
        return;
    }
    throw InvalidDataException("Укажите наличие спасжилета («Спасжилет в комплекте» или «Без спасжилета»).");
}

double WaterEquipment::calculateRentalCost(int hours) const {
    if (hours <= 0) throw InvalidDataException("Количество часов должно быть больше нуля.");
    double total = hourlyRate * hours;
    if (includesLifeJacket) total += 150.0;
    return total;
}

void WaterEquipment::serialize(std::ostream& os) const {
    os << "WATER;" << id << ";" << escapeField(manufacturer) << ";" << escapeField(name) << ";"
       << hourlyRate << ";" << deposit << ";"
       << (isRented ? "1" : "0") << ";" << escapeField(renterName) << ";"
       << escapeField(renterPhone) << ";" << escapeField(renterEmail) << ";"
       << static_cast<long long>(rentStartTime) << ";" << (includesLifeJacket ? "1" : "0") << "\n";
}