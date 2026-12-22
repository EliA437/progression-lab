#pragma once
#include "Chord.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace pl
{

    // Variable-order Markov model of one genre: counts which chord follows the previous two,
    // and backs off to the previous one when that pair is rare. Const use is thread-safe.
    class MarkovModel
    {
    public:
        using Dist = std::map<std::string, double>; // token -> weight (ordered, so a seed gives the same result everywhere)

        // "9:min7", or "0:maj/4" for a slash chord.
        static std::string token (const Chord& c)
        {
            auto t = std::to_string (c.degree) + ':' + c.quality;
            if (c.bassDegree >= 0)
                t += '/' + std::to_string (c.bassDegree);
            return t;
        }

        static std::string startToken (bool minor) { return minor ? "<minor>" : "<major>"; }

        void add (bool minor, const Progression& prog, double weight = 1.0)
        {
            std::vector<std::string> seq { startToken (minor) };
            for (const auto& chord : prog)
            {
                seq.push_back (token (chord));
                chords_.emplace (seq.back(), chord);
            }
            for (std::size_t i = 1; i < seq.size(); ++i)
            {
                order1_[seq[i - 1]][seq[i]] += weight;
                if (i >= 2)
                    order2_[{ seq[i - 2], seq[i - 1] }][seq[i]] += weight;
            }
            seen_.insert (seq);
        }

        // Probabilities of the next token after `seq` (which starts with a start token).
        // Empty if this genre has never seen the context.
        Dist next (const std::vector<std::string>& seq, double minCount = 3.0) const
        {
            if (seq.size() >= 2)
                if (auto it = order2_.find ({ seq[seq.size() - 2], seq.back() }); it != order2_.end() && total (it->second) >= minCount)
                    return normalise (it->second);
            if (!seq.empty())
                if (auto it = order1_.find (seq.back()); it != order1_.end())
                    return normalise (it->second);
            return {};
        }

        const Chord* chordFor (const std::string& t) const
        {
            const auto it = chords_.find (t);
            return it != chords_.end() ? &it->second : nullptr;
        }

        // True if this exact progression (and mode) was in the training data.
        bool contains (const std::vector<std::string>& seq) const { return seen_.count (seq) > 0; }

    private:
        static double total (const Dist& d)
        {
            double sum = 0;
            for (const auto& entry : d)
                sum += entry.second;
            return sum;
        }

        static Dist normalise (Dist d)
        {
            const double sum = total (d);
            for (auto& entry : d)
                entry.second /= sum;
            return d;
        }

        std::map<std::string, Dist> order1_;
        std::map<std::pair<std::string, std::string>, Dist> order2_;
        std::map<std::string, Chord> chords_;
        std::set<std::vector<std::string>> seen_;
    };

    struct GenParams
    {
        bool minor = false;
        int length = 4;
        double temperature = 1.0; // "weirdness": below 1 favours common moves, above 1 rare ones
    };

    // Models and their weights. One genre is a list of one; a blend is a list of several.
    using Mix = std::vector<std::pair<const MarkovModel*, double>>;

    // Returns nullopt if the data cannot produce a progression of that length.
    // Prefers results that loop back to their first chord and are not copies of training data.
    inline std::optional<Progression> generate (const Mix& mix, const GenParams& params, std::mt19937& rng)
    {
        if (params.length <= 0)
            return std::nullopt;

        constexpr int attempts = 20;
        constexpr int noveltyAttempts = 5;
        const auto wanted = static_cast<std::size_t> (params.length) + 1; // + the start token
        std::vector<std::string> copy; // fallback if every attempt copies the data

        const auto blend = [&mix] (const std::vector<std::string>& seq) {
            MarkovModel::Dist out;
            for (const auto& [model, weight] : mix)
                if (weight > 0)
                    for (const auto& [t, p] : model->next (seq))
                        out[t] += weight * p;
            return out;
        };

        const auto toProgression = [&mix] (const std::vector<std::string>& seq) {
            Progression out;
            for (std::size_t i = 1; i < seq.size(); ++i)
                for (const auto& [model, weight] : mix)
                    if (const auto* chord = model->chordFor (seq[i]))
                    {
                        out.push_back (*chord);
                        break;
                    }
            return out;
        };

        for (int attempt = 0; attempt < attempts; ++attempt)
        {
            std::vector<std::string> seq { MarkovModel::startToken (params.minor) };
            while (seq.size() < wanted)
            {
                const auto dist = blend (seq);
                if (dist.empty())
                    break; // dead end: try again

                const bool last = seq.size() == wanted - 1 && seq.size() > 1;
                std::vector<std::string> tokens;
                std::vector<double> weights;
                for (const auto& [t, p] : dist)
                {
                    double w = std::pow (p, 1.0 / std::max (params.temperature, 0.05));
                    if (last) // loop bonus: how likely is this chord to lead back to the first?
                    {
                        auto withCandidate = seq;
                        withCandidate.push_back (t);
                        const auto after = blend (withCandidate);
                        const auto back = after.find (seq[1]);
                        w *= 0.01 + (back != after.end() ? back->second : 0.0);
                    }
                    tokens.push_back (t);
                    weights.push_back (w);
                }
                std::discrete_distribution<std::size_t> pick (weights.begin(), weights.end());
                seq.push_back (tokens[pick (rng)]);
            }

            if (seq.size() < wanted)
                continue;

            const bool isCopy = std::any_of (mix.begin(), mix.end(), [&seq] (const auto& m) { return m.first->contains (seq); });
            if (isCopy && attempt < noveltyAttempts)
            {
                copy = seq;
                continue;
            }
            return toProgression (seq);
        }

        if (!copy.empty())
            return toProgression (copy);
        return std::nullopt;
    }

} // namespace pl
