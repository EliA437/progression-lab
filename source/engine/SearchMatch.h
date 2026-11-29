#pragma once
#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>
#include <vector>

namespace pl
{

    inline std::vector<std::string> lowerTokens (const std::string& text)
    {
        std::vector<std::string> tokens;
        std::istringstream in (text);
        for (std::string t; in >> t;)
        {
            std::transform (t.begin(), t.end(), t.begin(), [] (unsigned char c) { return static_cast<char> (std::tolower (c)); });
            tokens.push_back (std::move (t));
        }
        return tokens;
    }

    // True if the query's words appear as consecutive whole words in `text`
    // (case-insensitive). The last query word may be a prefix, so results appear as you type:
    //   text "I V vi IV"   query "vi IV" -> true,  "V vi" -> true,  "I vi" -> false,  "v" -> true (V, vi)
    inline bool matchesQuery (const std::string& text, const std::string& query)
    {
        const auto q = lowerTokens (query);
        if (q.empty())
            return true;
        const auto words = lowerTokens (text);
        if (q.size() > words.size())
            return false;

        for (std::size_t start = 0; start + q.size() <= words.size(); ++start)
        {
            bool ok = true;
            for (std::size_t j = 0; j < q.size() && ok; ++j)
            {
                const auto& w = words[start + j];
                ok = (j + 1 == q.size()) ? w.compare (0, q[j].size(), q[j]) == 0 : w == q[j];
            }
            if (ok)
                return true;
        }
        return false;
    }

}
