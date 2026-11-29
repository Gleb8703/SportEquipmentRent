#ifndef TEMPLATESANDUTILS_H
#define TEMPLATESANDUTILS_H

#include <vector>
#include <string>
#include <utility>
#include <QDateTime>

// ШАБЛОН ФУНКЦИИ: подсчет элементов в диапазоне итераторов по предикату
template <typename Iterator, typename Predicate>
int countMatchingItems(Iterator begin, Iterator end, Predicate pred) {
    int count = 0;
    for (auto it = begin; it != end; ++it) {
        if (pred(*it)) {
            ++count;
        }
    }
    return count;
}

// ШАБЛОН ФУНКЦИИ: сбор копий подходящих элементов по предикату
template <typename Iterator, typename Predicate>
std::vector<typename std::iterator_traits<Iterator>::value_type>
collectMatchingItems(Iterator begin, Iterator end, Predicate pred) {
    std::vector<typename std::iterator_traits<Iterator>::value_type> result;
    for (auto it = begin; it != end; ++it) {
        if (pred(*it)) {
            result.push_back(*it);
        }
    }
    return result;
}

// ШАБЛОН КЛАССА: универсальный журнал событий
template <typename T>
class HistoryLogger {
private:
    std::vector<std::pair<QString, T>> records;
public:
    void addRecord(const T& item) {
        QString timestamp = QDateTime::currentDateTime().toString("dd.MM.yyyy HH:mm:ss");
        records.emplace_back(timestamp, item);
    }

    const std::vector<std::pair<QString, T>>& getRecords() const {
        return records;
    }

    void clear() {
        records.clear();
    }

    size_t size() const {
        return records.size();
    }
};

#endif // TEMPLATESANDUTILS_H