#ifndef FILESTATESTORAGE_H
#define FILESTATESTORAGE_H

#include "IStateStorage.h"

class FileStateStorage : public IStateStorage {
private:
    std::string filePath;

    static std::string escape(const std::string& s);
    

public:
    static std::string unescape(const std::string& s);
    explicit FileStateStorage(const std::string& path = "sportsEq_state.txt");
    ~FileStateStorage() override = default;

    bool exists() const override;
    void save(const IEquipmentRepository& equipmentRepo,
              const IRentalRepository& rentalRepo) const override;
    void load(IEquipmentRepository& equipmentRepo,
              IRentalRepository& rentalRepo) const override;
    std::string getStoragePath() const override { return filePath; }
};

#endif // FILESTATESTORAGE_H