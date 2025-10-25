#include "ArduinoJson.h"
#include <cctype>
#include <cstddef>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

struct SensorReading {
    std::string type;
    float value;
    std::string unit;
    unsigned long timestamp;
    bool valid;
};

struct Stats {
    std::size_t count = 0;
    double total = 0.0;
};

struct CsvLoadResult {
    bool opened = false;
    std::size_t rowsRead = 0;
    std::vector<SensorReading> readings;
    std::vector<std::string> errors;
};

static std::string trim(std::string value) {
    auto begin = value.begin();
    while (begin != value.end() && std::isspace(static_cast<unsigned char>(*begin))) {
        ++begin;
    }
    auto end = value.end();
    while (end != begin && std::isspace(static_cast<unsigned char>(*(end - 1)))) {
        --end;
    }
    return std::string(begin, end);
}

static bool parseBool(const std::string& token, bool& out) {
    std::string lower;
    lower.reserve(token.size());
    for (char ch : token) {
        lower.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    if (lower == "true" || lower == "1" || lower == "yes" || lower == "y") {
        out = true;
        return true;
    }
    if (lower == "false" || lower == "0" || lower == "no" || lower == "n") {
        out = false;
        return true;
    }
    return false;
}

static bool parseLine(const std::string& line, SensorReading& reading, std::string& error) {
    std::stringstream ss(line);
    std::string field;
    std::vector<std::string> fields;
    while (std::getline(ss, field, ',')) {
        fields.push_back(trim(field));
    }
    if (fields.size() != 5) {
        error = "esperado 5 colunas, encontrado " + std::to_string(fields.size());
        return false;
    }

    try {
        reading.timestamp = static_cast<unsigned long>(std::stoul(fields[0]));
    } catch (const std::exception&) {
        error = "timestamp inválido: '" + fields[0] + "'";
        return false;
    }

    reading.type = fields[1];
    if (reading.type.empty()) {
        error = "tipo de sensor vazio";
        return false;
    }

    try {
        reading.value = std::stof(fields[2]);
    } catch (const std::exception&) {
        error = "valor inválido: '" + fields[2] + "'";
        return false;
    }

    if (fields[3].empty()) {
        error = "unidade não informada";
        return false;
    }
    reading.unit = fields[3];

    bool parsedBool = false;
    if (!parseBool(fields[4], parsedBool)) {
        error = "valor booleano inválido: '" + fields[4] + "'";
        return false;
    }
    reading.valid = parsedBool;
    return true;
}

static CsvLoadResult loadReadings(const std::string& path) {
    CsvLoadResult result;
    std::ifstream file(path);
    if (!file.is_open()) {
        return result;
    }

    result.opened = true;
    std::string header;
    if (!std::getline(file, header)) {
        return result;
    }

    std::string line;
    std::size_t lineNumber = 1; // header already consumed
    while (std::getline(file, line)) {
        ++lineNumber;
        if (line.find_first_not_of(" \t\r") == std::string::npos) {
            continue;
        }
        ++result.rowsRead;
        SensorReading reading;
        std::string error;
        if (parseLine(line, reading, error)) {
            result.readings.push_back(reading);
        } else {
            result.errors.push_back("Linha " + std::to_string(lineNumber) + ": " + error);
        }
    }

    return result;
}

int main() {
    const char* csvPath = "data/readings.csv";
    CsvLoadResult load = loadReadings(csvPath);

    DynamicJsonDocument doc(8192);

    JsonObject ingest = doc["ingest"].to<JsonObject>();
    ingest["source"] = csvPath;
    ingest["rowsRead"] = static_cast<unsigned long>(load.rowsRead);
    ingest["rowsSkipped"] = static_cast<unsigned long>(load.errors.size());
    ingest["rowsAccepted"] = static_cast<unsigned long>(load.readings.size());

    if (!load.opened) {
        ingest["status"] = "missing";
        ingest["message"] = "Arquivo CSV não pôde ser aberto.";
        serializeJson(doc, Serial);
        return 0;
    }

    ingest["status"] = load.errors.empty() ? "ok" : "partial";
    if (!load.errors.empty()) {
        JsonArray skipped = ingest.createNestedArray("skippedRows");
        for (const auto& err : load.errors) {
            skipped.add(err);
        }
    }

    JsonObject device = doc["device"].to<JsonObject>();
    device["id"] = "enviro-node-5";
    device["location"] = "Greenhouse #3";
    device["firmware"] = "1.5.0";

    JsonObject configuration = doc["configuration"].to<JsonObject>();
    configuration["samplingIntervalMs"] = 30000;
    configuration["reportingEndpoint"] = "https://api.example.com/telemetry";

    std::unordered_set<std::string> seenTypes;
    std::vector<std::string> typeOrder;
    for (const auto& reading : load.readings) {
        if (seenTypes.insert(reading.type).second) {
            typeOrder.push_back(reading.type);
        }
    }
    JsonArray sensorList = configuration.createNestedArray("sensors");
    for (const auto& type : typeOrder) {
        sensorList.add(type);
    }

    JsonArray historyArray = doc.createNestedArray("history");
    JsonArray alertsArray = doc.createNestedArray("alerts");
    std::map<std::string, Stats> statsByType;

    for (const auto& reading : load.readings) {
        JsonObject entry;
        entry["timestamp"] = reading.timestamp;
        entry["type"] = reading.type;
        entry["value"] = reading.value;
        entry["unit"] = reading.unit;
        entry["valid"] = reading.valid;
        historyArray.add(entry);

        Stats& stat = statsByType[reading.type];
        stat.count += 1;
        stat.total += reading.value;

        if (!reading.valid) {
            JsonObject alert;
            alert["type"] = reading.type;
            alert["reason"] = "sensor flagged reading as invalid";
            alert["timestamp"] = reading.timestamp;
            alertsArray.add(alert);
        } else if (reading.type == "temperature" && (reading.value < 18.0f || reading.value > 28.0f)) {
            JsonObject alert;
            alert["type"] = reading.type;
            alert["reason"] = "temperature out of comfort range";
            alert["value"] = reading.value;
            alert["timestamp"] = reading.timestamp;
            alertsArray.add(alert);
        } else if (reading.type == "co2" && reading.value > 800.0f) {
            JsonObject alert;
            alert["type"] = reading.type;
            alert["reason"] = "elevated CO2 levels";
            alert["value"] = reading.value;
            alert["timestamp"] = reading.timestamp;
            alertsArray.add(alert);
        }
    }

    JsonObject summary = doc["summary"].to<JsonObject>();
    summary["totalReadings"] = static_cast<unsigned long>(historyArray.size());
    summary["alertsRaised"] = static_cast<unsigned long>(alertsArray.size());

    JsonObject averages = summary.createNestedObject("averages");
    for (const auto& pair : statsByType) {
        const Stats& stat = pair.second;
        JsonObject metric = averages.createNestedObject(pair.first.c_str());
        metric["count"] = static_cast<unsigned long>(stat.count);
        metric["mean"] = stat.count > 0 ? stat.total / static_cast<double>(stat.count) : 0.0;
    }

    serializeJson(doc, Serial);
    return 0;
}
