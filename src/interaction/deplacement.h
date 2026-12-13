// Logique des deux modes de deplacement comparés dans l'étude :
// le glissement continu au stick et la téléportation.
// Aucune dépendance au moteur : le code est testé à part (tests/test_deplacement.cpp).
// Repère : x vers la droite, y vers le haut, z vers l'entrée. Unités : mètres et radians.
// Le lacet est celui de la tête : à lacet 0, on regarde vers -z.
#pragma once

#include <cmath>
#include <vector>

namespace salle {

struct Point {
    float x = 0.f, y = 0.f, z = 0.f;
};

// Obstacle au sol (appareil, banc...), vu de dessus.
struct Boite {
    float xmin, xmax, zmin, zmax;
};

// La salle est un rectangle centré sur l'origine du sol.
struct Limites {
    float demiLargeur;
    float demiLongueur;
    float marge = 0.30f;  // distance gardée aux murs
};

struct Axes {
    float avant = 0.f;  // -1 recule, +1 avance
    float cote = 0.f;   // -1 gauche, +1 droite
};

struct Resultat {
    bool ok = false;
    Point destination;
};

inline float Borner(float v, float bas, float haut) {
    return v < bas ? bas : (v > haut ? haut : v);
}

// Vrai si un disque de rayon donné, centré en (x, z), est libre de tout obstacle.
inline bool Libre(const std::vector<Boite>& obstacles, float x, float z, float rayon) {
    for (const Boite& b : obstacles) {
        if (x > b.xmin - rayon && x < b.xmax + rayon && z > b.zmin - rayon && z < b.zmax + rayon) {
            return false;
        }
    }
    return true;
}

inline bool DansLaSalle(const Limites& l, float x, float z) {
    const float mx = l.demiLargeur - l.marge, mz = l.demiLongueur - l.marge;
    return x >= -mx && x <= mx && z >= -mz && z <= mz;
}

// Glissement continu : avance de vitesse * dt dans la direction donnée par le stick,
// par petits pas pour ne jamais traverser un obstacle, et glisse le long d'un obstacle ou d'un mur.
inline Point Glisser(Point p, float lacet, Axes axes, float vitesse, float dt,
                     const Limites& limites, const std::vector<Boite>& obstacles, float rayon) {
    float norme = std::sqrt(axes.avant * axes.avant + axes.cote * axes.cote);
    if (norme < 1e-6f || dt <= 0.f) return p;
    if (norme > 1.f) {  // une diagonale n'est pas plus rapide
        axes.avant /= norme;
        axes.cote /= norme;
        norme = 1.f;
    }

    const float s = std::sin(lacet), c = std::cos(lacet);
    const float dx = -s * axes.avant + c * axes.cote;
    const float dz = -c * axes.avant - s * axes.cote;
    const float distance = vitesse * dt;

    const float PAS_MAX = 0.05f;
    int pas = (int)std::ceil(distance / PAS_MAX);
    if (pas < 1) pas = 1;
    const float px = dx * distance / pas, pz = dz * distance / pas;
    const float mx = limites.demiLargeur - limites.marge, mz = limites.demiLongueur - limites.marge;

    for (int i = 0; i < pas; ++i) {
        const float nx = Borner(p.x + px, -mx, mx);
        const float nz = Borner(p.z + pz, -mz, mz);
        if (Libre(obstacles, nx, nz, rayon)) {
            p.x = nx;
            p.z = nz;
        } else if (Libre(obstacles, nx, p.z, rayon)) {
            p.x = nx;
        } else if (Libre(obstacles, p.x, nz, rayon)) {
            p.z = nz;
        }
    }
    return p;
}

// Téléportation : le regard (direction normalisée) désigne un point du sol.
// Refus si on ne regarde pas vers le sol, si le point est trop loin,
// hors de la salle ou dans un obstacle. La hauteur de la tête ne change pas.
inline Resultat Teleporter(Point tete, Point regard, float porteeMax,
                           const Limites& limites, const std::vector<Boite>& obstacles, float rayon) {
    Resultat r;
    if (regard.y >= -1e-4f || tete.y <= 0.f) return r;
    const float t = -tete.y / regard.y;
    const float x = tete.x + regard.x * t;
    const float z = tete.z + regard.z * t;
    const float horizontale = std::sqrt((x - tete.x) * (x - tete.x) + (z - tete.z) * (z - tete.z));
    if (horizontale > porteeMax) return r;
    if (!DansLaSalle(limites, x, z)) return r;
    if (!Libre(obstacles, x, z, rayon)) return r;
    r.ok = true;
    r.destination = { x, tete.y, z };
    return r;
}

}  // namespace salle
