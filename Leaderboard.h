#pragma once
#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <algorithm>

struct ScoreEntry
{
    std::string name;
    int         score = 0;
    bool operator>(const ScoreEntry& o) const { return score > o.score; }
};

// Manages the top-10 high score list. Scores are stored in a plain text file
// where every name is padded to MAX_NAME_LEN characters so scores always
// start at the same column.
class Leaderboard
{
private:
    std::vector<ScoreEntry> m_entries;
    std::string             m_filePath;

public:
    explicit Leaderboard(const std::string& path = "assets/text_files/highscores.txt")
        : m_filePath(path)
    {
        load();
    }

    void load()
    {
        m_entries.clear();
        std::ifstream in(m_filePath);
        if (!in) return;

        std::string line;
        while (std::getline(in, line))
        {
            if (line.size() <= MAX_NAME_LEN) continue;
            std::string name = line.substr(0, MAX_NAME_LEN);
            std::string rest = line.substr(MAX_NAME_LEN);

            size_t start = rest.find_first_not_of(' ');
            if (start == std::string::npos) continue;

            try
            {
                int score = std::stoi(rest.substr(start));
                size_t end = name.find_last_not_of(' ');
                if (end != std::string::npos) name = name.substr(0, end + 1);
                if (!name.empty() && score >= 0)
                    m_entries.push_back({ name, score });
            }
            catch (...) { continue; }
        }
        sortEntries();
    }

    void addEntry(const std::string& name, int score)
    {
        if (name.empty()) return;
        m_entries.push_back({ name, score });
        sortEntries();
        if ((int)m_entries.size() > 10)
            m_entries.resize(10);
        save();
    }

    // Names are padded to this width in the file so scores line up neatly.
    // This value must match the name input limit set in Game.h (currently 16).
    static constexpr int MAX_NAME_LEN = 16;

    void save() const
    {
        std::ofstream out(m_filePath);
        if (!out) { std::cout << "Cannot write highscores!\n"; return; }
        for (const auto& e : m_entries)
        {
            std::string padded = e.name;
            if ((int)padded.size() < MAX_NAME_LEN)
                padded += std::string(MAX_NAME_LEN - padded.size(), ' ');
            out << padded << "  " << e.score << "\n";
        }
    }

    const std::vector<ScoreEntry>& entries() const { return m_entries; }

private:
    void sortEntries()
    {
        std::sort(m_entries.begin(), m_entries.end(),
            [](const ScoreEntry& a, const ScoreEntry& b) {
                return a.score > b.score;
            });
    }
};
