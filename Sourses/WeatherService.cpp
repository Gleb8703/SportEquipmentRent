#include "WeatherService.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>
#include <QUrlQuery>
#include <cmath>

WeatherService::WeatherService(QObject* parent)
    : QObject(parent) {
    snapshot_.cityName = city_.name;
    connect(&networkManager_, &QNetworkAccessManager::finished,
            this, &WeatherService::onNetworkReplyFinished);
}

const std::vector<CityPreset>& WeatherService::presetCities() {
    static const std::vector<CityPreset> cities = {
        {"Минск",          53.9006,  27.5590},
        {"Брест",          52.0976,  23.7341},
        {"Витебск",        55.1904,  30.2049},
        {"Москва",  55.7558,  37.6173},
        {"Рейкьявик",64.1466, -21.9426},
        {"Лондон", 51.5072,  -0.1276},
        {"Дубай",   25.2048,  55.2708}
    };
    return cities;
}

QString WeatherService::modeDisplayName(WeatherMode mode) {
    switch (mode) {
    case WeatherMode::LiveApi:           return "Реальная погода (Open-Meteo)";
    case WeatherMode::DemoSnowfall:      return "Демо: Снегопад";
    case WeatherMode::DemoPrecipitation: return "Демо: Осадки";
    case WeatherMode::DemoSunnyHot:      return "Демо: Солнечно и жарко";
    case WeatherMode::DemoNormal:        return "Демо: Обычная погода";
    default:                             return "Реальная погода";
    }
}

QString WeatherService::describeWmoCode(int code) {
    if (code == 0) return "Ясно";
    if (code == 1 || code == 2) return "Переменная облачность";
    if (code == 3) return "Пасмурно";
    if (code == 45 || code == 48) return "Туман";
    if (code >= 51 && code <= 57) return "Морось / осадки";
    if (code >= 61 && code <= 67) return "Дождь / осадки";
    if (code >= 71 && code <= 77) return "Снегопад";
    if (code >= 80 && code <= 82) return "Ливень / осадки";
    if (code == 85 || code == 86) return "Снегопад";
    if (code >= 95) return "Гроза / осадки";
    return QString("Код погоды %1").arg(code);
}

void WeatherService::setCity(const CityPreset& city) {
    city_ = city;
    snapshot_.cityName = city_.name;
    if (mode_ == WeatherMode::LiveApi) {
        requestWeather();
    } else {
        applyDemoSnapshot(mode_);
        emit weatherUpdated(snapshot_);
    }
}

void WeatherService::setMode(WeatherMode mode) {
    mode_ = mode;
    if (mode_ == WeatherMode::LiveApi) {
        requestWeather();
    } else {
        applyDemoSnapshot(mode_);
        emit weatherUpdated(snapshot_);
    }
}

void WeatherService::applyDemoSnapshot(WeatherMode demoMode) {
    snapshot_.cityName = city_.name;
    snapshot_.mode = demoMode;
    snapshot_.isDay = true;
    snapshot_.valid = true;

    switch (demoMode) {
    case WeatherMode::DemoSnowfall:
        snapshot_.temperatureC = -6.0;
        snapshot_.weatherCode = 73;
        snapshot_.conditionText = "Снегопад (демо)";
        break;
    case WeatherMode::DemoPrecipitation:
        snapshot_.temperatureC = 11.0;
        snapshot_.weatherCode = 61;
        snapshot_.conditionText = "Дождь / осадки (демо)";
        break;
    case WeatherMode::DemoSunnyHot:
        snapshot_.temperatureC = 30.0;
        snapshot_.weatherCode = 0;
        snapshot_.conditionText = "Солнечно и жарко (демо)";
        break;
    case WeatherMode::DemoNormal:
    case WeatherMode::LiveApi:
    default:
        snapshot_.temperatureC = 16.0;
        snapshot_.weatherCode = 1;
        snapshot_.conditionText = "Умеренная погода (демо)";
        break;
    }
}

void WeatherService::requestWeather() {
    if (mode_ != WeatherMode::LiveApi) {
        applyDemoSnapshot(mode_);
        emit weatherUpdated(snapshot_);
        return;
    }

    QUrl url("https://api.open-meteo.com/v1/forecast");
    QUrlQuery query;
    query.addQueryItem("latitude", QString::number(city_.latitude, 'f', 4));
    query.addQueryItem("longitude", QString::number(city_.longitude, 'f', 4));
    query.addQueryItem("current", "temperature_2m,weather_code,is_day");
    query.addQueryItem("timezone", "auto");
    url.setQuery(query);

    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::UserAgentHeader, "sportsEqSystem/1.0");

    snapshot_.conditionText = "Обновление...";
    emit weatherUpdated(snapshot_);

    networkManager_.get(req);
}

void WeatherService::onNetworkReplyFinished(QNetworkReply* reply) {
    if (!reply) return;
    reply->deleteLater();

    if (mode_ != WeatherMode::LiveApi) {
        return;
    }

    if (reply->error() != QNetworkReply::NoError) {
        snapshot_.valid = false;
        snapshot_.conditionText = "Нет связи с API";
        emit weatherError(QString("Ошибка запроса погоды (%1): %2")
                              .arg(city_.name, reply->errorString()));
        emit weatherUpdated(snapshot_);
        return;
    }

    QJsonParseError parseErr{};
    QJsonDocument doc = QJsonDocument::fromJson(reply->readAll(), &parseErr);
    if (parseErr.error != QJsonParseError::NoError || !doc.isObject()) {
        snapshot_.valid = false;
        snapshot_.conditionText = "Ошибка ответа API";
        emit weatherError("Некорректный JSON-ответ от Open-Meteo.");
        emit weatherUpdated(snapshot_);
        return;
    }

    QJsonObject root = doc.object();
    QJsonObject current = root.value("current").toObject();
    if (!current.contains("temperature_2m") || !current.contains("weather_code")) {
        snapshot_.valid = false;
        snapshot_.conditionText = "Нет данных о погоде";
        emit weatherError("В ответе Open-Meteo отсутствуют текущие показатели.");
        emit weatherUpdated(snapshot_);
        return;
    }

    snapshot_.cityName = city_.name;
    snapshot_.temperatureC = current.value("temperature_2m").toDouble();
    snapshot_.weatherCode = current.value("weather_code").toInt();
    snapshot_.isDay = (current.value("is_day").toInt(1) == 1);
    snapshot_.mode = WeatherMode::LiveApi;
    snapshot_.conditionText = describeWmoCode(snapshot_.weatherCode);
    snapshot_.valid = true;

    emit weatherUpdated(snapshot_);
}

PriceFactorInfo WeatherService::factorForCategory(const QString& categoryName) const {
    if (!snapshot_.valid && mode_ == WeatherMode::LiveApi) {
        return PriceFactorInfo{1.0, "×1.00", "Данные погоды недоступны, применён базовый тариф"};
    }

    int code = snapshot_.weatherCode;
    double temp = snapshot_.temperatureC;

    bool isSnowfall = (mode_ == WeatherMode::DemoSnowfall) ||
                      (code >= 71 && code <= 77) || (code == 85 || code == 86);

    bool isPrecipitation = (mode_ == WeatherMode::DemoPrecipitation) ||
                           (code >= 51 && code <= 67) || (code >= 71 && code <= 86) || (code >= 95);

    bool isSunnyAndHot = (mode_ == WeatherMode::DemoSunnyHot) ||
                         (((code == 0 || code == 1 || code == 2) && temp >= 25.0));

    if (categoryName == "Зимний инвентарь" && isSnowfall) {
        return PriceFactorInfo{1.25, "+25%", "Снегопад: надбавка +25% на зимний инвентарь"};
    }

    if (categoryName == "Велоспорт" && isPrecipitation) {
        return PriceFactorInfo{0.80, "-20%", "Осадки: скидка -20% на велоспорт"};
    }

    if (categoryName == "Водный инвентарь" && isSunnyAndHot) {
        return PriceFactorInfo{1.20, "+20%", "Солнечно и жарко: надбавка +20% на водный инвентарь"};
    }

    return PriceFactorInfo{1.0, "×1.00 (базовый)", "Особых погодных условий для категории нет"};
}