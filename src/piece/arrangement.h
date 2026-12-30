#pragma once

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "../interface/circuit.h"

namespace piece {

struct DimensionsSalle {
    float largeur = 6.f;
    float longueur = 8.f;
    float hauteur = 3.f;
};

struct ObjetPiece {
    std::string nom;
    float x = 0.f;
    float yBas = 0.f;
    float z = 0.f;
    float largeur = 1.f;
    float hauteur = 1.f;
    float profondeur = 1.f;
    int r = 200;
    int g = 200;
    int b = 200;
    bool mobile = false;
};

struct EtatPiece {
    DimensionsSalle salle;
    std::vector<ObjetPiece> objets;
};

inline bool EstNomMobileParDefaut(const std::string& nom) {
    return nom.rfind("haltere", 0) == 0;
}

inline float BornerReel(float v, float bas, float haut) {
    if (v < bas) {
        return bas;
    }
    if (v > haut) {
        return haut;
    }
    return v;
}

inline bool ChargerPiece(const std::string& chemin, EtatPiece& etat, std::vector<Poste>* postesRepli = nullptr) {
    FILE* f = std::fopen(chemin.c_str(), "rb");
    if (!f) {
        return false;
    }
    EtatPiece lu;
    std::vector<Poste> postesLus;
    bool salleLue = false;
    char ligne[512];
    while (std::fgets(ligne, sizeof(ligne), f)) {
        if (ligne[0] == '#' || ligne[0] == '\n' || ligne[0] == '\r') {
            continue;
        }
        float a = 0.f;
        float b = 0.f;
        float c = 0.f;
        float d = 0.f;
        float e = 0.f;
        float y = 0.f;
        int r = 0;
        int v = 0;
        int bl = 0;
        char nom[128];
        char etatMob[32];
        if (std::sscanf(ligne, "salle %f %f %f", &a, &b, &c) == 3) {
            if (a <= 0.f || b <= 0.f || c <= 0.f) {
                std::fclose(f);
                return false;
            }
            lu.salle.largeur = a / 100.f;
            lu.salle.longueur = b / 100.f;
            lu.salle.hauteur = c / 100.f;
            salleLue = true;
        } else if (std::sscanf(ligne, "objet_etat %127s %f %f %f %f %f %f %d %d %d %31s",
                               nom, &a, &y, &b, &c, &d, &e, &r, &v, &bl, etatMob) == 11) {
            if (c <= 0.f || d <= 0.f || e <= 0.f || y < 0.f) {
                std::fclose(f);
                return false;
            }
            ObjetPiece o;
            o.nom = nom;
            o.x = a / 100.f;
            o.yBas = y / 100.f;
            o.z = b / 100.f;
            o.largeur = c / 100.f;
            o.hauteur = d / 100.f;
            o.profondeur = e / 100.f;
            o.r = r;
            o.g = v;
            o.b = bl;
            o.mobile = std::strcmp(etatMob, "mobile") == 0;
            lu.objets.push_back(o);
        } else if (std::sscanf(ligne, "objet %127s %f %f %f %f %f %d %d %d",
                               nom, &a, &b, &c, &d, &e, &r, &v, &bl) == 9) {
            if (c <= 0.f || d <= 0.f || e <= 0.f) {
                std::fclose(f);
                return false;
            }
            ObjetPiece o;
            o.nom = nom;
            o.x = a / 100.f;
            o.yBas = 0.f;
            o.z = b / 100.f;
            o.largeur = c / 100.f;
            o.hauteur = d / 100.f;
            o.profondeur = e / 100.f;
            o.r = r;
            o.g = v;
            o.b = bl;
            o.mobile = EstNomMobileParDefaut(o.nom);
            lu.objets.push_back(o);
        } else if (std::sscanf(ligne, "poste %127s %f", nom, &a) == 2) {
            Poste p;
            p.nom = nom;
            p.duree = (int)std::round(a);
            postesLus.push_back(p);
        }
    }
    std::fclose(f);
    if (!salleLue || lu.objets.empty()) {
        return false;
    }
    etat = lu;
    if (postesRepli) {
        *postesRepli = postesLus;
    }
    return true;
}

inline bool EnregistrerPiece(const std::string& chemin, const EtatPiece& etat) {
    if (etat.salle.largeur <= 0.f || etat.salle.longueur <= 0.f || etat.salle.hauteur <= 0.f) {
        return false;
    }
    if (etat.objets.empty()) {
        return false;
    }
    FILE* f = std::fopen(chemin.c_str(), "wb");
    if (!f) {
        return false;
    }
    std::fprintf(f, "salle %.2f %.2f %.2f\n",
                 etat.salle.largeur * 100.f,
                 etat.salle.longueur * 100.f,
                 etat.salle.hauteur * 100.f);
    for (const ObjetPiece& o : etat.objets) {
        std::fprintf(f, "objet_etat %s %.2f %.2f %.2f %.2f %.2f %.2f %d %d %d %s\n",
                     o.nom.c_str(),
                     o.x * 100.f,
                     o.yBas * 100.f,
                     o.z * 100.f,
                     o.largeur * 100.f,
                     o.hauteur * 100.f,
                     o.profondeur * 100.f,
                     o.r,
                     o.g,
                     o.b,
                     o.mobile ? "mobile" : "fixe");
    }
    const bool erreur = std::ferror(f) != 0;
    const bool ferme = std::fclose(f) == 0;
    return !erreur && ferme;
}

inline int ChercherObjetSaisissable(const EtatPiece& etat, float tx, float ty, float tz,
                                    float rx, float ry, float rz, float distanceMax, bool autoriserFixes) {
    int meilleur = -1;
    float meilleurScore = 1e9f;
    for (size_t i = 0; i < etat.objets.size(); ++i) {
        const ObjetPiece& o = etat.objets[i];
        if (!autoriserFixes && !o.mobile) {
            continue;
        }
        const float cx = o.x;
        const float cy = o.yBas + o.hauteur * 0.5f;
        const float cz = o.z;
        const float dx = cx - tx;
        const float dy = cy - ty;
        const float dz = cz - tz;
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (dist > distanceMax || dist < 1e-4f) {
            continue;
        }
        const float align = (dx * rx + dy * ry + dz * rz) / dist;
        if (align < 0.5f) {
            continue;
        }
        const float score = dist - align * 0.8f;
        if (score < meilleurScore) {
            meilleurScore = score;
            meilleur = (int)i;
        }
    }
    return meilleur;
}

inline bool PoserObjet(EtatPiece& etat, size_t indice, float cibleX, float cibleZ, float margeMur = 0.05f) {
    if (indice >= etat.objets.size()) {
        return false;
    }
    ObjetPiece& o = etat.objets[indice];
    const float limiteX = etat.salle.largeur * 0.5f - o.largeur * 0.5f - margeMur;
    const float limiteZ = etat.salle.longueur * 0.5f - o.profondeur * 0.5f - margeMur;
    const float nx = (limiteX > 0.f) ? BornerReel(cibleX, -limiteX, limiteX) : 0.f;
    const float nz = (limiteZ > 0.f) ? BornerReel(cibleZ, -limiteZ, limiteZ) : 0.f;

    float yPose = 0.f;
    if (o.mobile) {
        for (size_t i = 0; i < etat.objets.size(); ++i) {
            if (i == indice) {
                continue;
            }
            const ObjetPiece& sup = etat.objets[i];
            if (sup.mobile) {
                continue;
            }
            const bool chevaucheX = std::fabs(nx - sup.x) <= (sup.largeur * 0.5f + o.largeur * 0.25f);
            const bool chevaucheZ = std::fabs(nz - sup.z) <= (sup.profondeur * 0.5f + o.profondeur * 0.25f);
            const float sommet = sup.yBas + sup.hauteur;
            if (chevaucheX && chevaucheZ && sommet <= etat.salle.hauteur - o.hauteur && sommet > yPose) {
                yPose = sommet;
            }
        }
    }
    o.x = nx;
    o.yBas = yPose;
    o.z = nz;
    return true;
}

}
