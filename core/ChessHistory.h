#pragma once
#include <string>
#include <vector>

struct HistoricGame {
    std::string title;
    std::string players;
    std::string event;
    std::string year;
    std::string lesson;
    std::string pgn;
    std::string sourceUrl;
    int featuredPly = 0; // Tvyal pahin skzbnakan dirqy, 0-n nshanakum e arajin qaylic araj
};

namespace ChessHistory {
const std::vector<HistoricGame>& games();
}
