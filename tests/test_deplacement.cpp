// Tests de src/interaction/deplacement.h.
// Compiler : clang++ -std=c++17 -Wall -Wextra tests/test_deplacement.cpp -o test_deplacement
#include "../src/interaction/deplacement.h"

#include <cmath>
#include <cstdio>

using namespace salle;

static int echecs = 0;

static void Verifier(const char* nom, bool condition) {
    std::printf("%s : %s\n", condition ? "OK    " : "ECHEC ", nom);
    if (!condition) ++echecs;
}

static bool Proche(float a, float b, float tolerance = 1e-3f) {
    return std::fabs(a - b) <= tolerance;
}

int main() {
    const float PI = 3.14159265f;
    const Limites salle6x8{ 3.f, 4.f };
    const std::vector<Boite> aucun;
    const float RAYON = 0.25f;

    {
        Point p = Glisser({ 0.f, 1.7f, 0.f }, 0.f, { 1.f, 0.f }, 1.f, 1.f, salle6x8, aucun, RAYON);
        Verifier("avancer d'1 m a lacet 0 va vers -z", Proche(p.x, 0.f) && Proche(p.z, -1.f));
    }
    {
        Point p = Glisser({ 0.f, 1.7f, 0.f }, PI * 0.5f, { 1.f, 0.f }, 1.f, 1.f, salle6x8, aucun, RAYON);
        Verifier("avancer d'1 m a lacet 90 degres va vers -x", Proche(p.x, -1.f) && Proche(p.z, 0.f, 1e-3f));
    }
    {
        Point p = Glisser({ 0.f, 1.7f, 0.f }, 0.f, { 0.f, 1.f }, 1.f, 1.f, salle6x8, aucun, RAYON);
        Verifier("pas de cote a droite va vers +x", Proche(p.x, 1.f) && Proche(p.z, 0.f));
    }
    {
        Point p = Glisser({ 0.f, 1.7f, 0.f }, 0.f, { 1.f, 1.f }, 1.f, 1.f, salle6x8, aucun, RAYON);
        const float d = std::sqrt(p.x * p.x + p.z * p.z);
        Verifier("la diagonale n'est pas plus rapide (distance 1 m)", Proche(d, 1.f));
    }
    {
        Point p = Glisser({ 0.f, 1.7f, 0.f }, 0.f, { 0.f, 0.f }, 1.f, 1.f, salle6x8, aucun, RAYON);
        Verifier("sans stick, on ne bouge pas", Proche(p.x, 0.f) && Proche(p.z, 0.f));
    }
    {
        Point p = Glisser({ 0.f, 1.7f, 3.f }, 0.f, { -1.f, 0.f }, 1.f, 2.f, salle6x8, aucun, RAYON);
        Verifier("on s'arrete a la marge du mur (z = 3,7)", Proche(p.z, 3.7f));
    }
    {
        const std::vector<Boite> obstacle = { { -0.5f, 0.5f, -2.f, -1.f } };
        Point p = Glisser({ 0.f, 1.7f, 0.f }, 0.f, { 1.f, 0.f }, 3.f, 1.f, salle6x8, obstacle, RAYON);
        Verifier("un obstacle n'est jamais traverse a 3 m/s", p.z > -0.75f - 0.06f && Libre(obstacle, p.x, p.z, RAYON));
    }
    {
        const std::vector<Boite> obstacle = { { -0.5f, 0.5f, -2.f, -1.f } };
        Point p = Glisser({ 0.6f, 1.7f, 0.f }, 0.f, { 1.f, 0.f }, 1.f, 3.f, salle6x8, obstacle, RAYON);
        Verifier("on longe l'obstacle sans le traverser", Libre(obstacle, p.x, p.z, RAYON));
    }

    const float c45 = std::sqrt(0.5f);
    {
        Resultat r = Teleporter({ 0.f, 1.7f, 0.f }, { 0.f, -c45, -c45 }, 6.f, salle6x8, aucun, RAYON);
        Verifier("regard a -45 degres : arrivee a 1,7 m devant", r.ok && Proche(r.destination.z, -1.7f) && Proche(r.destination.y, 1.7f));
    }
    {
        Resultat r = Teleporter({ 0.f, 1.7f, 0.f }, { 0.f, 0.f, -1.f }, 6.f, salle6x8, aucun, RAYON);
        Verifier("regard horizontal : refus", !r.ok);
    }
    {
        const float a = 10.f * PI / 180.f;
        Resultat r = Teleporter({ 0.f, 1.7f, 0.f }, { 0.f, -std::sin(a), -std::cos(a) }, 6.f, salle6x8, aucun, RAYON);
        Verifier("point a plus de 6 m : refus", !r.ok);
    }
    {
        Resultat r = Teleporter({ 0.f, 1.7f, -2.5f }, { 0.f, -c45, -c45 }, 6.f, salle6x8, aucun, RAYON);
        Verifier("point vise a z = -4,2 m, hors de la salle : refus", !r.ok);
    }
    {
        const std::vector<Boite> obstacle = { { -0.5f, 0.5f, -2.f, -1.f } };
        Resultat r = Teleporter({ 0.f, 1.7f, 0.f }, { 0.f, -c45, -c45 }, 6.f, salle6x8, obstacle, RAYON);
        Verifier("point dans un obstacle : refus", !r.ok);
    }

    std::printf(echecs == 0 ? "\nTous les tests passent.\n" : "\n%d test(s) en echec.\n", echecs);
    return echecs == 0 ? 0 : 1;
}
