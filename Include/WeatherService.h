#ifndef WEATHERSERVICE_H
#define WEATHERSERVICE_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QString>
#include <vector>

enum class WeatherMode {
    LiveApi,
    DemoSnowfall,
    DemoPrecipitation,
    DemoSunnyHot,
    DemoNormal
};

struct CityPreset {
    QString name;
    double latitude;
    double longitude;
};

struct WeatherSnapshot {
    QString cityName = "Минск";
    double temperatureC = 0.0;
    int weatherCode = 0;
    bool isDay = true;
    WeatherMode mode = WeatherMode::LiveApi;
    QString conditionText = "Ожидание данных";
    bool valid = false;
};

struct PriceFactorInfo {
    double multiplier = 1.0;
    QString badgeText = "×1.00 (базовый)";
    QString reasonText = "Погодный коэффициент не применяется";
};

class WeatherService : public QObject {
    Q_OBJECT

public:
    explicit WeatherService(QObject* parent = nullptr);

    static const std::vector<CityPreset>& presetCities();
    static QString modeDisplayName(WeatherMode mode);
    static QString describeWmoCode(int code);

    void setCity(const CityPreset& city);
    CityPreset currentCity() const { return city_; }

    void setMode(WeatherMode mode);
    WeatherMode currentMode() const { return mode_; }

    WeatherSnapshot currentSnapshot() const { return snapshot_; }

    void requestWeather();

    // Расчёт коэффициента для категории инвентаря с учётом текущей погоды/демо-режима
    PriceFactorInfo factorForCategory(const QString& categoryName) const;

signals:
    void weatherUpdated(const WeatherSnapshot& snapshot);
    void weatherError(const QString& errorMessage);

private slots:
    void onNetworkReplyFinished(QNetworkReply* reply);

private:
    void applyDemoSnapshot(WeatherMode demoMode);

    QNetworkAccessManager networkManager_;
    CityPreset city_{"Минск", 53.9006, 27.5590};
    WeatherMode mode_ = WeatherMode::LiveApi;
    WeatherSnapshot snapshot_;
};

#endif // WEATHERSERVICE_H