#include "EquipmentCategory.h"
//#include "InvalidDataException.h"
#include "Exceptions.h"

EquipmentCategory::EquipmentCategory(const std::string& name) {
    if (name.empty()) {
        throw InvalidDataException("Название категории не может быть пустым.");
    }
    categoryName = name;
}