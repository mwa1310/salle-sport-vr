#include "../src/piece/arrangement.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>

using namespace piece;

static int echecs = 0;

static void Verifier(bool condition, const char* nom) {
    std::printf("%s : %s\n", condition ? "OK   " : "ECHEC", nom);
    if (!condition) {
        ++echecs;
    }
}

static bool Proche(float a, float b, float tol = 1e-3f) {
    return std::fabs(a - b) <= tol;
}

static int TrouverIndice(const EtatPiece& etat, const std::string& nom) {
    for (size_t i = 0; i < etat.objets.size(); ++i) {
        if (etat.objets[i].nom == nom) {
            return (int)i;
        }
    }
    return -1;
}

int main() {
    EtatPiece etat;
    Verifier(ChargerPiece("src/piece/salle.txt", etat), "chargement de src/piece/salle.txt");
    Verifier(Proche(etat.salle.largeur, 6.f) && Proche(etat.salle.longueur, 8.f) && Proche(etat.salle.hauteur, 3.f),
             "dimensions de la salle lues");
    Verifier(etat.objets.size() == 9, "neuf objets charges");

    const int iHaltere = TrouverIndice(etat, "haltere_1");
    const int iBanc = TrouverIndice(etat, "banc");
    Verifier(iHaltere >= 0 && etat.objets[(size_t)iHaltere].mobile, "haltere_1 est mobile par defaut");
    Verifier(iBanc >= 0 && !etat.objets[(size_t)iBanc].mobile, "banc est fixe par defaut");

    const int refusFixe = ChercherObjetSaisissable(etat, -1.8f, 1.7f, 0.8f, 0.f, -0.5f, -0.866f, 2.5f, false);
    Verifier(refusFixe == -1, "appareil fixe refuse hors mode reamenagement");

    const int okFixe = ChercherObjetSaisissable(etat, -1.8f, 1.7f, 0.8f, 0.f, -0.5f, -0.866f, 2.5f, true);
    Verifier(okFixe == iBanc, "appareil fixe saisissable en mode reamenagement");

    const int okHaltere = ChercherObjetSaisissable(etat, -2.5f, 1.0f, 2.35f, 0.f, -0.6f, 0.8f, 2.5f, false);
    Verifier(okHaltere == iHaltere, "haltere_1 saisissable en mode normal");

    Verifier(PoserObjet(etat, (size_t)iHaltere, -1.8f, -0.6f), "pose de haltere_1 sur le banc");
    Verifier(Proche(etat.objets[(size_t)iHaltere].yBas, 0.45f), "haltere_1 repose sur la hauteur du banc (0,45 m)");

    Verifier(PoserObjet(etat, (size_t)iBanc, -10.f, -10.f), "pose du banc bornee dans la salle");
    Verifier(etat.objets[(size_t)iBanc].x >= -3.f + 0.6f && etat.objets[(size_t)iBanc].z >= -4.f + 0.25f,
             "le banc ne traverse pas les murs");

    const std::string fichierTest = "test_arrangement_tmp.txt";
    Verifier(EnregistrerPiece(fichierTest, etat), "enregistrement de l'arrangement");

    EtatPiece relu;
    Verifier(ChargerPiece(fichierTest, relu), "rechargement dans une nouvelle instance");
    Verifier(relu.objets.size() == etat.objets.size(), "nombre d'objets conserve apres rechargement");
    const int iHaltereRelu = TrouverIndice(relu, "haltere_1");
    const int iBancRelu = TrouverIndice(relu, "banc");
    Verifier(iHaltereRelu >= 0 && Proche(relu.objets[(size_t)iHaltereRelu].x, etat.objets[(size_t)iHaltere].x) &&
             Proche(relu.objets[(size_t)iHaltereRelu].yBas, 0.45f) &&
             Proche(relu.objets[(size_t)iHaltereRelu].z, etat.objets[(size_t)iHaltere].z) &&
             relu.objets[(size_t)iHaltereRelu].mobile,
             "position, hauteur et mobilite de haltere_1 identiques apres rechargement");
    Verifier(iBancRelu >= 0 && Proche(relu.objets[(size_t)iBancRelu].x, etat.objets[(size_t)iBanc].x) &&
             Proche(relu.objets[(size_t)iBancRelu].z, etat.objets[(size_t)iBanc].z) &&
             !relu.objets[(size_t)iBancRelu].mobile,
             "position et statut fixe du banc identiques apres rechargement");

    const float xAvantRefus = relu.objets[(size_t)iBancRelu].x;
    Verifier(!ChargerPiece("fichier_arrangement_inexistant.txt", relu) &&
             Proche(relu.objets[(size_t)iBancRelu].x, xAvantRefus),
             "refus d'un fichier absent sans alterer l'etat");

    {
        std::ofstream f("test_arrangement_corrompu.txt", std::ios::trunc);
        f << "salle -100 800 300\n";
    }
    Verifier(!ChargerPiece("test_arrangement_corrompu.txt", relu) &&
             Proche(relu.objets[(size_t)iBancRelu].x, xAvantRefus),
             "refus d'un fichier corrompu sans alterer l'etat");

    std::remove(fichierTest.c_str());
    std::remove("test_arrangement_corrompu.txt");
    std::printf("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
