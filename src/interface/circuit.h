#pragma once
#include <cstddef>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

struct Poste {
    std::string nom;
    int duree;
};

class Circuit {
public:
    static const std::size_t NB_POSTES = 6;

    bool Charger(const std::string& chemin) {
        std::ifstream f(chemin);
        if (!f) return false;
        std::vector<Poste> lus;
        std::set<std::string> noms;
        std::string ligne;
        while (std::getline(f, ligne)) {
            if (!ligne.empty() && ligne.back() == '\r') ligne.pop_back();
            if (ligne.empty()) continue;
            const std::size_t sep = ligne.find(';');
            if (sep == std::string::npos || sep == 0) return false;
            Poste p;
            p.nom = ligne.substr(0, sep);
            try {
                std::size_t fin = 0;
                const std::string texte = ligne.substr(sep + 1);
                p.duree = std::stoi(texte, &fin);
                if (fin != texte.size()) return false;
            } catch (...) {
                return false;
            }
            if (p.duree <= 0) return false;
            if (!noms.insert(p.nom).second) return false;
            lus.push_back(p);
        }
        if (lus.size() != NB_POSTES) return false;
        postes_ = lus;
        return true;
    }

    bool Enregistrer(const std::string& chemin) const {
        std::ofstream f(chemin, std::ios::trunc);
        if (!f) return false;
        for (const Poste& p : postes_) f << p.nom << ';' << p.duree << '\n';
        return static_cast<bool>(f);
    }

    bool Deplacer(std::size_t de, std::size_t vers) {
        if (de >= postes_.size() || vers >= postes_.size()) return false;
        const Poste p = postes_[de];
        postes_.erase(postes_.begin() + static_cast<std::ptrdiff_t>(de));
        postes_.insert(postes_.begin() + static_cast<std::ptrdiff_t>(vers), p);
        return true;
    }

    const std::vector<Poste>& Postes() const { return postes_; }
    std::size_t Taille() const { return postes_.size(); }

private:
    std::vector<Poste> postes_;
};
