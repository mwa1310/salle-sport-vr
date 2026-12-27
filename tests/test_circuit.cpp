#include <cstdio>
#include <fstream>
#include <string>
#include "../src/interface/circuit.h"
#include "../src/interface/minuteur.h"

static int echecs = 0;

static void Verifier(bool condition, const char* nom) {
    std::printf("%s : %s\n", condition ? "OK" : "ECHEC", nom);
    if (!condition) ++echecs;
}

static void Ecrire(const std::string& chemin, const std::string& texte) {
    std::ofstream f(chemin, std::ios::trunc);
    f << texte;
}

static std::string Ordre(const Circuit& c) {
    std::string s;
    for (const Poste& p : c.Postes()) s += p.nom + ",";
    return s;
}

int main() {
    Ecrire("t_ok.txt", "tapis;60\nvelo;45\nrack;60\nbanc;30\npoulie;60\nsac;90\n");
    Circuit c;
    Verifier(c.Charger("t_ok.txt") && c.Taille() == 6, "chargement de six postes");
    Verifier(c.Postes()[1].duree == 45, "duree lue");

    const std::string avant = Ordre(c);
    Verifier(c.Deplacer(0, 3) && Ordre(c) == "velo,rack,banc,tapis,poulie,sac,", "deplacement d'un poste");
    const std::string apres = Ordre(c);
    Verifier(!c.Deplacer(9, 0) && Ordre(c) == apres, "refus hors limites, ordre inchange");
    Verifier(!c.Deplacer(0, 6) && Ordre(c) == apres, "refus vers hors limites, ordre inchange");
    (void)avant;

    Ecrire("t_court.txt", "tapis;60\nvelo;45\n");
    Verifier(!c.Charger("t_court.txt") && Ordre(c) == apres, "refus de cinq postes ou moins, etat inchange");
    Ecrire("t_double.txt", "tapis;60\ntapis;45\nrack;60\nbanc;30\npoulie;60\nsac;90\n");
    Verifier(!c.Charger("t_double.txt") && Ordre(c) == apres, "refus d'un nom en double, etat inchange");
    Ecrire("t_duree.txt", "tapis;0\nvelo;45\nrack;60\nbanc;30\npoulie;60\nsac;90\n");
    Verifier(!c.Charger("t_duree.txt") && Ordre(c) == apres, "refus d'une duree nulle, etat inchange");
    Ecrire("t_texte.txt", "tapis;abc\nvelo;45\nrack;60\nbanc;30\npoulie;60\nsac;90\n");
    Verifier(!c.Charger("t_texte.txt") && Ordre(c) == apres, "refus d'une duree non numerique, etat inchange");
    Verifier(!c.Charger("fichier_absent.txt") && Ordre(c) == apres, "refus d'un fichier absent, etat inchange");

    Verifier(c.Enregistrer("t_sortie.txt"), "enregistrement");
    Circuit relu;
    Verifier(relu.Charger("t_sortie.txt") && Ordre(relu) == apres, "rechargement identique");

    Minuteur m;
    Verifier(!m.Demarrer(0.0) && !m.Actif(), "refus d'une duree nulle pour le minuteur");
    Verifier(m.Demarrer(60.0) && m.Actif() && m.Restant() == 60.0, "demarrage a 60 s");
    Verifier(m.Avancer(25.0) && m.Restant() == 35.0, "avance de 25 s");
    Verifier(!m.Avancer(-5.0) && m.Restant() == 35.0, "refus d'un pas negatif, temps inchange");
    Verifier(m.Avancer(40.0) && m.Termine() && !m.Actif() && m.Restant() == 0.0, "fin du minuteur sans valeur negative");
    Verifier(!m.Avancer(1.0) && m.Restant() == 0.0, "pas apres la fin, refuse");

    Verifier(m.Demarrer(5.0) && !m.Termine() && m.Actif() && m.Restant() == 5.0, "redemarrage apres la fin remet termine a faux");
    Verifier(!m.Demarrer(-1.0) && m.Actif() && m.Restant() == 5.0 && !m.Termine(), "refus d'une duree negative, minuteur inchange");

    std::remove("t_ok.txt");
    std::remove("t_court.txt");
    std::remove("t_double.txt");
    std::remove("t_duree.txt");
    std::remove("t_texte.txt");
    std::remove("t_sortie.txt");
    std::printf("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
