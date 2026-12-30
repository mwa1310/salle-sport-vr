#include "NKWindow/Core/NkEntry.h"
#include "NKWindow/EntryPoints/NkWindowsDesktop.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRHI/Core/NkDeviceInitInfo.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"
#include "NKImage/Core/NkImage.h"
#include "NKRenderer/Materials/NkMaterial.h"
#include "NKFont/NkFont.h"
#include "NKFont/Embedded/NkFontEmbedded.h"
#include "NKFileSystem/NkPath.h"
#include "NKTime/NkChrono.h"
#include "NKAudio/NkAudio.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "deplacement.h"
#include "../interface/circuit.h"
#include "../interface/minuteur.h"
#include "../piece/arrangement.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <utility>
#include <vector>

using namespace nkentseu;
using namespace nkentseu::renderer;

static const int L = 640;
static const int H = 720;
static const double BUDGET_MS = 11.1;
static const unsigned IMAGES_ECHAUFFEMENT = 30;
static const unsigned IMAGES_MESUREES = 600;
static const float PI_RAD = 3.14159265f;
static const float HAUTEUR_PANNEAU = 0.25f;
static const float ALTITUDE_PANNEAU = 1.90f;
static const float RAYON_JOUEUR = 0.25f;
static const float PORTEE_TELEPORTATION = 6.0f;
static const float DISTANCE_POSTE = 1.60f;
static const float DISTANCE_SAISIE = 2.50f;
static const float DISTANCE_TENUE = 0.80f;
static const float CRAN_ROTATION = 30.f * PI_RAD / 180.f;
static const float PAS_TANGAGE = 5.f * PI_RAD / 180.f;

static std::string Fmt(const char* f, ...) {
    char tampon[4096];
    va_list a;
    va_start(a, f);
    std::vsnprintf(tampon, sizeof(tampon), f, a);
    va_end(a);
    return tampon;
}

static void EcrireTexte(const std::string& chemin, const std::string& texte) {
    if (FILE* f = std::fopen(chemin.c_str(), "wb")) {
        std::fputs(texte.c_str(), f);
        std::fclose(f);
    }
}

static float LireReel(const char* nom, float defaut) {
    const char* v = std::getenv(nom);
    if (v) {
        return (float)std::atof(v);
    }
    return defaut;
}

struct Salle {
    float largeur = 6.f;
    float longueur = 8.f;
    float hauteur = 3.f;
};

struct Objet {
    std::string nom;
    NkVec3f centre;
    NkVec3f taille;
    NkVec3f teinte;
};

struct Panneau {
    std::string fichier;
    int w = 0;
    int h = 0;
    NkVec3f centre;
    size_t indicePoste = 0;
};

struct Clavier {
    bool avant = false;
    bool arriere = false;
    bool gauche = false;
    bool droite = false;
};

static FILE* OuvrirFichier(const char* varEnv, const char* relatif, std::string& chemin) {
    const char* env = std::getenv(varEnv);
    const std::string r(relatif);
    const std::string essais[] = {
        env ? env : "",
        r,
        "../" + r,
        "../../" + r,
        "../salle-sport-vr/" + r,
        "../../salle-sport-vr/" + r,
        "../../../salle-sport-vr/" + r
    };
    for (const std::string& e : essais) {
        if (e.empty()) {
            continue;
        }
        if (FILE* f = std::fopen(e.c_str(), "rb")) {
            chemin = e;
            return f;
        }
    }
    return nullptr;
}

static bool TrouverChemin(const char* varEnv, const char* relatif, std::string& chemin) {
    FILE* f = OuvrirFichier(varEnv, relatif, chemin);
    if (!f) {
        return false;
    }
    std::fclose(f);
    return true;
}

static std::string DossierParent(const std::string& chemin) {
    const size_t pos = chemin.find_last_of("/\\");
    if (pos == std::string::npos) {
        return "";
    }
    return chemin.substr(0, pos + 1);
}

static std::vector<Objet> ConvertirObjets(const piece::EtatPiece& etat, int indiceExclu) {
    std::vector<Objet> res;
    for (size_t i = 0; i < etat.objets.size(); ++i) {
        if ((int)i == indiceExclu) {
            continue;
        }
        const piece::ObjetPiece& src = etat.objets[i];
        Objet o;
        o.nom = src.nom;
        o.taille = { src.largeur, src.hauteur, src.profondeur };
        o.centre = { src.x, src.yBas + src.hauteur * 0.5f, src.z };
        o.teinte = { src.r / 255.f, src.g / 255.f, src.b / 255.f };
        res.push_back(o);
    }
    return res;
}

static std::vector<salle::Boite> ConstruireObstacles(const piece::EtatPiece& etat, int indiceExclu) {
    std::vector<salle::Boite> obstacles;
    for (size_t i = 0; i < etat.objets.size(); ++i) {
        if ((int)i == indiceExclu) {
            continue;
        }
        const piece::ObjetPiece& o = etat.objets[i];
        if (o.mobile) {
            continue;
        }
        salle::Boite b;
        b.xmin = o.x - o.largeur * 0.5f;
        b.xmax = o.x + o.largeur * 0.5f;
        b.zmin = o.z - o.profondeur * 0.5f;
        b.zmax = o.z + o.profondeur * 0.5f;
        obstacles.push_back(b);
    }
    return obstacles;
}

static const Objet* ChercherObjet(const std::vector<Objet>& objets, const std::string& nom) {
    for (const Objet& o : objets) {
        if (o.nom == nom) {
            return &o;
        }
    }
    return nullptr;
}

static const piece::ObjetPiece* ChercherObjetPiece(const piece::EtatPiece& etat, const std::string& nom) {
    for (const piece::ObjetPiece& o : etat.objets) {
        if (o.nom == nom) {
            return &o;
        }
    }
    return nullptr;
}

static bool CreerPanneau(NkFont* police, const nkft_uint8* px, int aw, int ah, const std::string& texte,
                         const std::string& fichier, const char* flip, int& W, int& H) {
    const int MARGE = 4;
    float largeurTexte = 0.f;
    for (unsigned char c : texte) {
        if (c >= 128) {
            continue;
        }
        const NkFontGlyph* g = police->FindGlyph((NkFontCodepoint)c);
        if (g) {
            largeurTexte += g->advanceX;
        }
    }
    W = (int)std::ceil(largeurTexte) + 2 * MARGE;
    H = (int)std::ceil(police->ascent - police->descent) + 2 * MARGE;
    if (W <= 2 * MARGE || H <= 2 * MARGE) {
        return false;
    }

    NkImage img = NkImage::Create(W, H, 4, 0x0B6B3AFFu);
    const float base = police->ascent + (float)MARGE;
    float curseur = (float)MARGE;

    for (unsigned char c : texte) {
        if (c >= 128) {
            continue;
        }
        const NkFontGlyph* g = police->FindGlyph((NkFontCodepoint)c);
        if (!g) {
            continue;
        }
        if (g->visible && g->x1 > g->x0 && g->y1 > g->y0) {
            const int xa = (int)std::floor(curseur + g->x0);
            const int xb = (int)std::ceil(curseur + g->x1);
            const int ya = (int)std::floor(base + g->y0);
            const int yb = (int)std::ceil(base + g->y1);
            for (int y = ya; y < yb; ++y) {
                for (int x = xa; x < xb; ++x) {
                    if (x < 0 || y < 0 || x >= W || y >= H) {
                        continue;
                    }
                    const float fx = ((float)x + 0.5f - (curseur + g->x0)) / (g->x1 - g->x0);
                    const float fy = ((float)y + 0.5f - (base + g->y0)) / (g->y1 - g->y0);
                    if (fx < 0.f || fx > 1.f || fy < 0.f || fy > 1.f) {
                        continue;
                    }
                    const float u = g->u0 + fx * (g->u1 - g->u0);
                    const float v = g->v0 + fy * (g->v1 - g->v0);
                    int sx = (int)(u * (float)aw);
                    int sy = (int)(v * (float)ah);
                    if (sx < 0) {
                        sx = 0;
                    }
                    if (sy < 0) {
                        sy = 0;
                    }
                    if (sx >= aw) {
                        sx = aw - 1;
                    }
                    if (sy >= ah) {
                        sy = ah - 1;
                    }
                    const float a = (float)px[sy * aw + sx] / 255.f;
                    const math::NkColor fond = img.GetPixel(x, y);
                    img.SetPixel(x, y, math::NkColor((uint8)((float)fond.r * (1.f - a) + 255.f * a),
                                                     (uint8)((float)fond.g * (1.f - a) + 255.f * a),
                                                     (uint8)((float)fond.b * (1.f - a) + 255.f * a), 255));
                }
            }
        }
        curseur += g->advanceX;
    }

    NkImage pourMur = img.Copy();
    if (std::strchr(flip, 'v')) {
        pourMur.FlipVertical();
    }
    if (std::strchr(flip, 'h')) {
        pourMur.FlipHorizontal();
    }
    pourMur.SavePNG(fichier.c_str());
    return true;
}

static std::vector<Panneau> GenererPanneaux(const std::vector<Poste>& postes, const std::vector<Objet>& objets,
                                            const char* flip, unsigned revision) {
    std::vector<Panneau> panneaux;
    NkFontAtlas atlas;
    NkFontEmbedded::AddToAtlas(atlas, NkEmbeddedFontId::Inter, 32.f);
    NkFont* police = atlas.fonts[0];
    nkft_uint8* px = nullptr;
    nkft_int32 aw = 0;
    nkft_int32 ah = 0;
    if (police && atlas.Build()) {
        atlas.GetTexDataAsAlpha8(&px, &aw, &ah);
    }
    if (!px || aw <= 0 || ah <= 0) {
        std::printf("Atlas de la police non construit : aucun panneau\n");
        return panneaux;
    }
    for (size_t i = 0; i < postes.size(); ++i) {
        const Objet* cible = ChercherObjet(objets, postes[i].nom);
        if (!cible) {
            std::printf("Poste %zu (%s) : aucun objet de ce nom, panneau ignore\n", i + 1, postes[i].nom.c_str());
            continue;
        }
        Panneau p;
        if (revision == 0) {
            p.fichier = Fmt("panneau_poste%zu.png", i + 1);
        } else {
            p.fichier = Fmt("panneau_poste%zu_r%u.png", i + 1, revision);
        }
        const std::string texte = Fmt("Poste %zu : %s (%d s)", i + 1, postes[i].nom.c_str(), postes[i].duree);
        if (!CreerPanneau(police, px, aw, ah, texte, p.fichier, flip, p.w, p.h)) {
            continue;
        }
        p.centre = { cible->centre.x, ALTITUDE_PANNEAU, cible->centre.z };
        p.indicePoste = i;
        panneaux.push_back(p);
    }
    return panneaux;
}

static void MettreAJourCentresPanneaux(std::vector<Panneau>& panneaux, const std::vector<Poste>& postes,
                                       const piece::EtatPiece& etat) {
    for (Panneau& p : panneaux) {
        if (p.indicePoste >= postes.size()) {
            continue;
        }
        const piece::ObjetPiece* cible = ChercherObjetPiece(etat, postes[p.indicePoste].nom);
        if (cible) {
            p.centre = { cible->x, ALTITUDE_PANNEAU, cible->z };
        }
    }
}

static NkDrawCall3D Pave(NkMeshHandle mesh, NkVec3f c, NkVec3f t, NkVec3f teinte, bool ombre = true) {
    NkDrawCall3D dc;
    dc.mesh = mesh;
    dc.transform = NkMat4f::Translate(c) * NkMat4f::Scale(t);
    dc.tint = teinte;
    dc.castShadow = ombre;
    dc.aabb.min = { c.x - t.x * 0.5f, c.y - t.y * 0.5f, c.z - t.z * 0.5f };
    dc.aabb.max = { c.x + t.x * 0.5f, c.y + t.y * 0.5f, c.z + t.z * 0.5f };
    return dc;
}

static std::vector<NkDrawCall3D> ConstruireSalle(NkRenderer* rendu, const Salle& s, const std::vector<Objet>& objets,
                                                 const std::vector<Panneau>& panneaux, size_t posteActif,
                                                 bool circuitTermine, std::vector<size_t>& indicesPoteaux) {
    NkMeshSystem* meshes = rendu->GetMeshSystem();
    const NkMeshHandle cube = meshes->GetCube();
    const float E = 0.1f;
    const NkVec3f mur = { 0.72f, 0.70f, 0.66f };
    const NkVec3f clair = { 0.85f, 0.85f, 0.85f };
    std::vector<NkDrawCall3D> v;
    indicesPoteaux.clear();

    NkDrawCall3D sol;
    sol.mesh = meshes->GetPlane();
    sol.transform = NkMat4f::Translate({ 0.f, 0.f, 0.f }) * NkMat4f::Scale({ s.largeur, 1.f, s.longueur });
    sol.tint = { 0.45f, 0.40f, 0.35f };
    sol.castShadow = false;
    sol.aabb.min = { -s.largeur * 0.5f, -0.01f, -s.longueur * 0.5f };
    sol.aabb.max = {  s.largeur * 0.5f,  0.01f,  s.longueur * 0.5f };
    v.push_back(sol);

    const float zm = s.longueur * 0.5f + E * 0.5f;
    const float xm = s.largeur * 0.5f + E * 0.5f;
    v.push_back(Pave(cube, { 0.f, s.hauteur * 0.5f, -zm }, { s.largeur + 2 * E, s.hauteur, E }, mur));
    v.push_back(Pave(cube, { 0.f, s.hauteur * 0.5f,  zm }, { s.largeur + 2 * E, s.hauteur, E }, mur));
    v.push_back(Pave(cube, { -xm, s.hauteur * 0.5f, 0.f }, { E, s.hauteur, s.longueur }, mur));
    v.push_back(Pave(cube, {  xm, s.hauteur * 0.5f, 0.f }, { E, s.hauteur, s.longueur }, mur));
    v.push_back(Pave(cube, { 0.f, s.hauteur + E * 0.5f, 0.f }, { s.largeur + 2 * E, E, s.longueur + 2 * E }, clair));

    for (int i = 0; i < 10; ++i) {
        const NkVec3f couleur = (i % 2 == 0) ? NkVec3f{ 0.85f, 0.15f, 0.15f } : NkVec3f{ 0.95f, 0.95f, 0.95f };
        v.push_back(Pave(cube, { -s.largeur * 0.5f + 0.2f + 0.05f + 0.1f * i, 0.01f, -s.longueur * 0.5f + 0.1f },
                         { 0.1f, 0.02f, 0.04f }, couleur, false));
    }

    for (const Objet& o : objets) {
        v.push_back(Pave(cube, o.centre, o.taille, o.teinte));
    }

    NkLoadOptions opts;
    opts.useClampEdge = true;
    for (const Panneau& p : panneaux) {
        NkTexHandle tex = rendu->GetTextures()->Load(NkString(p.fichier.c_str()), opts);
        NkMaterial* mat = NkMaterial::Create(rendu->GetMaterials(), NkMaterialType::NK_PBR_METALLIC);
        mat->SetAlbedoMap(tex);
        const float largeur = HAUTEUR_PANNEAU * (float)p.w / (float)p.h;
        NkDrawCall3D planche = Pave(cube, p.centre, { largeur, HAUTEUR_PANNEAU, 0.02f }, { 1.f, 1.f, 1.f });
        planche.material = mat->GetInstHandle();
        v.push_back(planche);
        const float basPlanche = p.centre.y - HAUTEUR_PANNEAU * 0.5f;
        const bool actif = !circuitTermine && p.indicePoste == posteActif;
        const NkVec3f couleurPoteau = actif ? NkVec3f{ 0.15f, 0.85f, 0.25f } : NkVec3f{ 0.3f, 0.3f, 0.32f };
        indicesPoteaux.push_back(v.size());
        v.push_back(Pave(cube, { p.centre.x, basPlanche * 0.5f, p.centre.z - 0.03f }, { 0.04f, basPlanche, 0.04f },
                         couleurPoteau));
    }
    return v;
}

static void MettreAJourPoteaux(std::vector<NkDrawCall3D> scenes[2], const std::vector<Panneau>& panneaux,
                               const std::vector<size_t> indicesPoteaux[2], int nbYeux, size_t posteActif,
                               bool circuitTermine) {
    for (int i = 0; i < nbYeux; ++i) {
        for (size_t k = 0; k < panneaux.size() && k < indicesPoteaux[i].size(); ++k) {
            const bool actif = !circuitTermine && panneaux[k].indicePoste == posteActif;
            scenes[i][indicesPoteaux[i][k]].tint = actif ? NkVec3f{ 0.15f, 0.85f, 0.25f } : NkVec3f{ 0.3f, 0.3f, 0.32f };
        }
    }
}

static void MettreAJourPositionBip(const std::vector<Poste>& postes, const piece::EtatPiece& etat,
                                   size_t posteActif, audio::VoiceParams& voixBip) {
    if (posteActif >= postes.size()) {
        return;
    }
    const piece::ObjetPiece* cible = ChercherObjetPiece(etat, postes[posteActif].nom);
    if (!cible) {
        return;
    }
    voixBip.source3d.position[0] = cible->x;
    voixBip.source3d.position[1] = cible->yBas + cible->hauteur * 0.5f;
    voixBip.source3d.position[2] = cible->z;
}

struct Tete {
    float lacet = 0.f;
    float tangage = 0.f;
    NkVec3f position = { 0.f, 1.70f, 0.f };
    float ecart = 0.063f;

    NkVec3f Regard() const {
        return { -std::sin(lacet) * std::cos(tangage), std::sin(tangage), -std::cos(lacet) * std::cos(tangage) };
    }

    NkVec3f Droite() const {
        return { std::cos(lacet), 0.f, -std::sin(lacet) };
    }

    NkVec3f Oeil(int cote) const {
        const NkVec3f d = Droite();
        const float k = cote * ecart * 0.5f;
        return { position.x + d.x * k, position.y, position.z + d.z * k };
    }
};

struct MesureAudioStereo {
    double rmsGauche = 0.0;
    double rmsDroit = 0.0;
    double ecartDb = 0.0;
};

static MesureAudioStereo MesurerBipStereo(const Tete& tete, const NkVec3f& sourcePos,
                                          const audio::AudioSample& bip) {
    audio::AudioEngine& son = audio::AudioEngine::Instance();
    son.StopAll();
    const NkVec3f regard = tete.Regard();
    son.SetListenerPosition(tete.position.x, tete.position.y, tete.position.z);
    son.SetListenerOrientation(regard.x, regard.y, regard.z, 0.f, 1.f, 0.f);

    audio::VoiceParams vp;
    vp.volume = 0.25f;
    vp.source3d.position[0] = sourcePos.x;
    vp.source3d.position[1] = sourcePos.y;
    vp.source3d.position[2] = sourcePos.z;
    vp.source3d.positional = true;
    vp.source3d.minDistance = 0.5f;
    vp.source3d.maxDistance = 15.0f;
    son.Play(bip, vp);

    const int frames = 4800;
    std::vector<float32> tampon((size_t)frames * 2, 0.f);
    son.RenderToBuffer(tampon.data(), frames, 2);
    son.StopAll();

    double sommeG = 0.0;
    double sommeD = 0.0;
    for (int i = 0; i < frames; ++i) {
        const double g = (double)tampon[(size_t)i * 2];
        const double d = (double)tampon[(size_t)i * 2 + 1];
        sommeG += g * g;
        sommeD += d * d;
    }
    MesureAudioStereo res;
    res.rmsGauche = std::sqrt(sommeG / (double)frames);
    res.rmsDroit = std::sqrt(sommeD / (double)frames);
    if (res.rmsGauche > 1e-9 && res.rmsDroit > 1e-9) {
        res.ecartDb = 20.0 * std::log10(res.rmsDroit / res.rmsGauche);
    }
    return res;
}

static int ExecuterVerificationSon(const Salle& salle, const std::vector<Objet>& objets,
                                   const std::vector<Poste>& postes) {
    audio::AudioEngineConfig cfg;
    cfg.backend = audio::AudioBackendType::NULL_OUTPUT;
    cfg.sampleRate = 48000;
    cfg.channels = 2;
    cfg.enableMasterLimiter = false;
    if (!audio::AudioEngine::Instance().Initialize(cfg)) {
        std::printf("Echec initialisation NKAudio en mode NULL_OUTPUT\n");
        return 1;
    }
    audio::AudioSample bip = audio::AudioGenerator::GenerateTone(880.f, 0.15f);

    std::string rapport;
    rapport += "Verification directionnelle du bip 3D (NKAudio, backend NULL_OUTPUT, RenderToBuffer, 48000 Hz, 4800 frames = 0,10 s)\n";
    rapport += "Bip : 880 Hz, 0,15 s, volume 0,25, minDistance 0,5 m, maxDistance 15,0 m.\n";
    rapport += "Convention : ecart dB = 20*log10(RMS_droit / RMS_gauche) ; negatif = gauche plus fort, positif = droit plus fort.\n\n";

    struct CasTest {
        const char* nom;
        NkVec3f posTete;
        float lacetDeg;
        NkVec3f posSource;
        const char* attendu;
    };

    std::vector<CasTest> cas = {
        { "Source a gauche (-2, 1.7, 0), tete face -z", { 0.f, 1.70f, 0.f }, 0.f, { -2.f, 1.70f, 0.f }, "gauche" },
        { "Source devant (0, 1.7, -2), tete face -z", { 0.f, 1.70f, 0.f }, 0.f, { 0.f, 1.70f, -2.f }, "centre" },
        { "Source a droite (+2, 1.7, 0), tete face -z", { 0.f, 1.70f, 0.f }, 0.f, { 2.f, 1.70f, 0.f }, "droite" },
        { "Source en (0, 1.7, -2), tete tournee +90 deg a gauche (regard -x)", { 0.f, 1.70f, 0.f }, 90.f, { 0.f, 1.70f, -2.f }, "droite" },
        { "Source en (0, 1.7, -2), tete tournee -90 deg a droite (regard +x)", { 0.f, 1.70f, 0.f }, -90.f, { 0.f, 1.70f, -2.f }, "gauche" },
        { "Attenuation distance 1 m devant", { 0.f, 1.70f, 0.f }, 0.f, { 0.f, 1.70f, -1.f }, "proche" },
        { "Attenuation distance 4 m devant", { 0.f, 1.70f, 0.f }, 0.f, { 0.f, 1.70f, -4.f }, "loin" }
    };

    const NkVec3f depart = { 0.f, 1.70f, salle.longueur * 0.5f - 0.8f };
    if (postes.size() >= 2) {
        const Objet* o1 = ChercherObjet(objets, postes[0].nom);
        const Objet* o2 = ChercherObjet(objets, postes[1].nom);
        if (o1) {
            cas.push_back({ "Scene reelle : depart vers poste 1 (tapis, devant-gauche)", depart, 0.f, o1->centre, "gauche" });
        }
        if (o2) {
            cas.push_back({ "Scene reelle : depart vers poste 2 (velo, devant-droite)", depart, 0.f, o2->centre, "droite" });
        }
    }

    int echecs = 0;
    double rmsProche = 0.0;
    double rmsLoin = 0.0;
    for (const CasTest& c : cas) {
        Tete t;
        t.position = c.posTete;
        t.lacet = c.lacetDeg * PI_RAD / 180.f;
        t.tangage = 0.f;
        const MesureAudioStereo m = MesurerBipStereo(t, c.posSource, bip);
        bool ok = false;
        if (std::strcmp(c.attendu, "gauche") == 0) {
            ok = m.rmsGauche > m.rmsDroit * 1.05;
        } else if (std::strcmp(c.attendu, "droite") == 0) {
            ok = m.rmsDroit > m.rmsGauche * 1.05;
        } else if (std::strcmp(c.attendu, "centre") == 0) {
            ok = m.rmsGauche > 1e-4 && std::fabs(m.ecartDb) < 0.2;
        } else if (std::strcmp(c.attendu, "proche") == 0) {
            rmsProche = 0.5 * (m.rmsGauche + m.rmsDroit);
            ok = rmsProche > 1e-4;
        } else if (std::strcmp(c.attendu, "loin") == 0) {
            rmsLoin = 0.5 * (m.rmsGauche + m.rmsDroit);
            ok = rmsLoin > 1e-5 && rmsProche > rmsLoin * 1.5;
        }
        if (!ok) {
            ++echecs;
        }
        std::string champDb;
        if (m.rmsDroit < 1e-6 && m.rmsGauche > 1e-4) {
            champDb = "gauche seul";
        } else if (m.rmsGauche < 1e-6 && m.rmsDroit > 1e-4) {
            champDb = "droit seul";
        } else {
            champDb = Fmt("%+.2f dB", m.ecartDb);
        }
        const std::string ligne = Fmt("%s | %-65s | RMS_G=%.5f | RMS_D=%.5f | %s\n",
                                      ok ? "OK   " : "ECHEC", c.nom, m.rmsGauche, m.rmsDroit, champDb.c_str());
        rapport += ligne;
    }

    rapport += Fmt("\nBilan : %d echec(s) sur %zu cas.\n", echecs, cas.size());
    EcrireTexte("verification_son.txt", rapport);
    std::printf("%s", rapport.c_str());

    audio::AudioEngine::Instance().Shutdown();
    audio::AudioLoader::Free(bip);
    return echecs == 0 ? 0 : 1;
}

struct Stats {
    double moyenne = 0;
    double mediane = 0;
    double pire = 0;
    int depassements = 0;
};

static Stats Calculer(std::vector<double> v) {
    Stats s;
    if (v.empty()) {
        return s;
    }
    double total = 0;
    for (double d : v) {
        total += d;
        if (d > s.pire) {
            s.pire = d;
        }
        if (d > BUDGET_MS) {
            ++s.depassements;
        }
    }
    s.moyenne = total / v.size();
    std::sort(v.begin(), v.end());
    const size_t n = v.size();
    s.mediane = (n % 2) ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) * 0.5;
    return s;
}

static NkLightDesc Soleil() {
    NkLightDesc l;
    l.type = NkLightType::NK_DIRECTIONAL;
    l.direction = { -0.5f, -1.f, -0.35f };
    l.color = { 1.f, 0.96f, 0.88f };
    l.intensity = 3.f;
    l.castShadow = false;
    return l;
}

static float DistanceHorizontale(const NkVec3f& a, const NkVec3f& b) {
    const float dx = a.x - b.x;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dz * dz);
}

static std::string DateHeureLocale() {
    const std::time_t maintenant = std::time(nullptr);
    const std::tm* locale = std::localtime(&maintenant);
    char tampon[64] = "inconnue";
    if (locale) {
        std::strftime(tampon, sizeof(tampon), "%Y-%m-%d %H:%M:%S", locale);
    }
    return tampon;
}

static void EnregistrerChronoPassation(const std::string& cheminChrono, const std::string& personne, int ordre,
                                       bool modeTeleportation, double tempsTotal, const double tempsPostes[6],
                                       int contacts, int teleportsRefuses) {
    bool existe = false;
    if (FILE* fCheck = std::fopen(cheminChrono.c_str(), "rb")) {
        existe = true;
        std::fclose(fCheck);
    }
    FILE* f = std::fopen(cheminChrono.c_str(), "ab");
    if (!f) {
        std::printf("Echec d'ecriture de %s\n", cheminChrono.c_str());
        return;
    }
    if (!existe) {
        std::fputs("personne,ordre,mode,temps_total_s,t_poste1,t_poste2,t_poste3,t_poste4,t_poste5,t_poste6,contacts,teleports_refuses,date_heure,machine\n", f);
    }
    const char* machine = std::getenv("COMPUTERNAME") ? std::getenv("COMPUTERNAME") : "inconnue";
    const std::string horodatage = DateHeureLocale();
    const char* nomMode = modeTeleportation ? "teleportation" : "glissement";
    const std::string ligne = Fmt("%s,%d,%s,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%s,%s\n",
                                  personne.c_str(), ordre, nomMode, tempsTotal,
                                  tempsPostes[0], tempsPostes[1], tempsPostes[2],
                                  tempsPostes[3], tempsPostes[4], tempsPostes[5],
                                  contacts, teleportsRefuses, horodatage.c_str(), machine);
    std::fputs(ligne.c_str(), f);
    std::fclose(f);
    std::printf("Chrono brut ajoute a %s :\n%s", cheminChrono.c_str(), ligne.c_str());
}

static std::string TitreFenetre(bool modeTeleportation, bool modePassation, const std::string& codePassation,
                                bool chronoActif, bool modeReamenagement, const piece::EtatPiece& etat,
                                int objetTenu, const std::vector<Poste>& postes, size_t posteActif,
                                bool circuitTermine, const Minuteur& minuteur, float ecart) {
    const char* mode = modeTeleportation ? "Teleportation" : "Glissement";
    std::string titre = Fmt("Salle de sport | Mode: %s", mode);
    if (modePassation) {
        titre += Fmt(" | Passation %s (%s)", codePassation.c_str(), chronoActif ? "en cours" : "pret");
    }
    if (modeReamenagement) {
        titre += " | Reamenagement";
    }
    if (objetTenu >= 0 && (size_t)objetTenu < etat.objets.size()) {
        titre += Fmt(" | Tient: %s", etat.objets[(size_t)objetTenu].nom.c_str());
    }
    if (circuitTermine || posteActif >= postes.size()) {
        titre += " | Circuit termine";
    } else if (!modePassation && minuteur.Actif()) {
        const int sec = (int)std::ceil(minuteur.Restant());
        titre += Fmt(" | Poste %zu/%zu: %s (%d s)",
                     posteActif + 1, postes.size(), postes[posteActif].nom.c_str(), sec);
    } else {
        titre += Fmt(" | Poste %zu/%zu: %s",
                     posteActif + 1, postes.size(), postes[posteActif].nom.c_str());
    }
    titre += Fmt(" | IPD %.1f mm", ecart * 1000.f);
    return titre;
}

int nkmain(const NkEntryState&) {
    const char* passationEnv = std::getenv("PASSATION");
    const bool modePassation = passationEnv != nullptr && passationEnv[0] != '\0';
    const std::string codePassation = modePassation ? std::string(passationEnv) : std::string();
    const int ordrePassation = (int)LireReel("ORDRE", 1.f);

    piece::EtatPiece etat;
    std::vector<Poste> postesRepli;
    std::string cheminSalle;
    bool salleLue = false;
    if (TrouverChemin("SALLE", "src/piece/salle.txt", cheminSalle)) {
        salleLue = piece::ChargerPiece(cheminSalle, etat, &postesRepli);
    }
    if (salleLue) {
        std::printf("Salle lue dans %s (%zu objets)\n", cheminSalle.c_str(), etat.objets.size());
    } else {
        std::printf("Fichier de salle introuvable, valeurs par defaut\n");
    }

    std::string cheminArrangement;
    const char* arrangementEnv = std::getenv("ARRANGEMENT");
    if (arrangementEnv != nullptr && arrangementEnv[0] != '\0') {
        cheminArrangement = arrangementEnv;
    } else if (!cheminSalle.empty()) {
        cheminArrangement = DossierParent(cheminSalle) + "arrangement.txt";
    } else {
        cheminArrangement = "src/piece/arrangement.txt";
    }

    if (!modePassation) {
        piece::EtatPiece etatArrangement;
        if (piece::ChargerPiece(cheminArrangement, etatArrangement)) {
            etat = etatArrangement;
            std::printf("Arrangement recharge depuis %s (%zu objets)\n", cheminArrangement.c_str(), etat.objets.size());
        }
    }

    Salle salle = { etat.salle.largeur, etat.salle.longueur, etat.salle.hauteur };
    std::vector<Objet> objetsTous = ConvertirObjets(etat, -1);

    Circuit circuit;
    std::string cheminCircuit;
    bool circuitCharge = false;
    if (TrouverChemin("CIRCUIT", "src/piece/circuit.txt", cheminCircuit)) {
        circuitCharge = circuit.Charger(cheminCircuit);
    }

    std::vector<Poste> postes;
    if (circuitCharge) {
        postes = circuit.Postes();
        std::printf("Circuit lu dans %s (%zu postes)\n", cheminCircuit.c_str(), postes.size());
    } else {
        postes = postesRepli;
        std::printf("Circuit non trouve dans src/piece/circuit.txt, repli sur salle.txt (%zu postes)\n", postes.size());
    }

    if (std::getenv("VERIFIER_SON") != nullptr) {
        return ExecuterVerificationSon(salle, objetsTous, postes);
    }

    std::string cheminPassations;
    std::string cheminChrono = "results/chrono_brut.csv";
    if (TrouverChemin("PASSATIONS_CSV", "results/passations.csv", cheminPassations)) {
        cheminChrono = DossierParent(cheminPassations) + "chrono_brut.csv";
    }

    int objetTenu = -1;
    bool modeReamenagement = false;
    std::vector<Objet> objets = ConvertirObjets(etat, objetTenu);
    salle::Limites limites{ salle.largeur * 0.5f, salle.longueur * 0.5f, 0.30f };
    std::vector<salle::Boite> obstacles = ConstruireObstacles(etat, objetTenu);

    Tete tete;
    tete.ecart = LireReel("IPD_MM", 63.f) / 1000.f;
    tete.lacet = modePassation ? 0.f : (LireReel("LACET_DEG", 0.f) * PI_RAD / 180.f);
    tete.tangage = LireReel("TANGAGE_DEG", -5.f) * PI_RAD / 180.f;
    tete.position = { 0.f, 1.70f, salle.longueur * 0.5f - 0.8f };
    const float vitesseGlissement = LireReel("VITESSE_MS", 1.0f);
    const char* modeEnv = std::getenv("MODE");
    bool modeTeleportation = modeEnv != nullptr && std::strcmp(modeEnv, "teleport") == 0;
    if (modePassation && modeTeleportation && tete.tangage > -15.f * PI_RAD / 180.f) {
        tete.tangage = -25.f * PI_RAD / 180.f;
    }
    const bool garder = modePassation || (std::getenv("GARDER") != nullptr);
    const char* flip = std::getenv("FLIP") ? std::getenv("FLIP") : "h";
    const int nbYeux = (LireReel("YEUX", 2.f) < 1.5f) ? 1 : 2;
    const bool optim = (LireReel("OPTIM", 1.f) >= 0.5f);
    const bool sansVsync = std::getenv("SANS_VSYNC") != nullptr;
    const char* fichierMesures = std::getenv("FICHIER_MESURES") ? std::getenv("FICHIER_MESURES") : "mesures_image.txt";

    unsigned revisionPanneaux = 0;
    std::vector<Panneau> panneaux = GenererPanneaux(postes, objetsTous, flip, revisionPanneaux);

    NkWindowConfig cfgFenetre;
    cfgFenetre.title = "Salle de sport";
    cfgFenetre.width = 1280;
    cfgFenetre.height = 720;
    NkWindow fenetre(cfgFenetre);
    if (!fenetre.IsValid()) {
        return 1;
    }

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    NkIDevice* device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (!device) {
        return 1;
    }
    const char* nomBackend = NkGraphicsApiName(device->GetApi());

    NkRendererConfig cfgEcran = NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height);
    cfgEcran.vsync = !sansVsync;
    NkRenderer* rEcran = NkRenderer::Create(device, cfgEcran);
    if (!rEcran || !rEcran->Initialize()) {
        return 1;
    }
    rEcran->SetVSync(!sansVsync);

    size_t posteActif = 0;
    bool circuitTermine = postes.empty();
    Minuteur minuteur;
    int derniereSecondeAffichee = -1;

    NkOffscreenTarget* cibles[2] = { nullptr, nullptr };
    NkRenderer* rendus[2] = { nullptr, nullptr };
    std::vector<NkDrawCall3D> scenes[2];
    std::vector<size_t> indicesPoteaux[2];
    bool synchroRendu[2] = { true, true };
    for (int i = 0; i < nbYeux; ++i) {
        NkOffscreenDesc od;
        od.width = L;
        od.height = H;
        od.hasDepth = true;
        od.hdr = false;
        od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
        od.readable = true;
        od.readback = true;
        od.name = i == 0 ? "Oeil_Gauche" : "Oeil_Droit";
        cibles[i] = rEcran->CreateOffscreen(od);
        if (!cibles[i]) {
            return 1;
        }

        NkRendererConfig cfgSalle = NkRendererConfig::ForGame(devInit.api, L, H);
        cfgSalle.Disable(NK_SS_RENDER2D);
        cfgSalle.Disable(NK_SS_TEXT);
        cfgSalle.Disable(NK_SS_OVERLAY);
        cfgSalle.Enable(NK_SS_OFFSCREEN);
        cfgSalle.vsync = !sansVsync;
        if (optim) {
            cfgSalle.Disable(NK_SS_SHADOW);
            cfgSalle.Disable(NK_SS_POST_PROCESS);
            cfgSalle.Disable(NK_SS_VFX);
            cfgSalle.Disable(NK_SS_ANIMATION);
            cfgSalle.hdr = false;
            cfgSalle.postProcess.bloom = false;
            cfgSalle.postProcess.ssao = false;
            cfgSalle.postProcess.fxaa = false;
            cfgSalle.postProcess.aces = false;
        }
        rendus[i] = NkRenderer::Create(device, cfgSalle);
        if (!rendus[i] || !rendus[i]->Initialize()) {
            return 1;
        }
        rendus[i]->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cibles[i]->GetColorResult()));
        rendus[i]->SetRenderSizeOverride(L, H);
        scenes[i] = ConstruireSalle(rendus[i], salle, objets, panneaux, posteActif, circuitTermine, indicesPoteaux[i]);
    }

    bool sonActif = false;
    if (std::getenv("SANS_SON") == nullptr) {
        audio::AudioEngineConfig cfgSon;
        cfgSon.sampleRate = 48000;
        sonActif = audio::AudioEngine::Instance().Initialize(cfgSon);
    }
    audio::AudioSample bip = audio::AudioGenerator::GenerateTone(880.f, 0.15f);
    audio::VoiceParams voixBip;
    voixBip.volume = 0.25f;
    voixBip.source3d.position[0] = 0.f;
    voixBip.source3d.position[1] = 1.f;
    voixBip.source3d.position[2] = 0.f;
    voixBip.source3d.positional = true;
    voixBip.source3d.minDistance = 0.5f;
    voixBip.source3d.maxDistance = 15.0f;
    MettreAJourPositionBip(postes, etat, posteActif, voixBip);
    auto dernierBip = std::chrono::steady_clock::now() - std::chrono::seconds(2);

    auto ReconstruireScene = [&]() {
        salle = { etat.salle.largeur, etat.salle.longueur, etat.salle.hauteur };
        limites = { salle.largeur * 0.5f, salle.longueur * 0.5f, 0.30f };
        objets = ConvertirObjets(etat, objetTenu);
        obstacles = ConstruireObstacles(etat, objetTenu);
        MettreAJourCentresPanneaux(panneaux, postes, etat);
        for (int i = 0; i < nbYeux; ++i) {
            scenes[i] = ConstruireSalle(rendus[i], salle, objets, panneaux, posteActif, circuitTermine, indicesPoteaux[i]);
            synchroRendu[i] = true;
        }
        MettreAJourPositionBip(postes, etat, posteActif, voixBip);
    };

    std::printf("Commandes : Z/Q/S/D ou fleches (glissement), Tab ou M (mode %s), Espace/T (teleportation), Gauche/Droite (rotation 30 deg), R/F (tangage), G (saisir/poser), P (reamenagement), K/F5 (enregistrer), L/F9 (recharger), Entree (valider poste), O (reordonner circuit), -/= (IPD), Echap (quitter)\n",
                modeTeleportation ? "teleportation" : "glissement");
    if (modePassation) {
        std::printf("Mode PASSATION actif : personne=%s, ordre=%d, mode=%s (chrono demarre au premier mouvement)\n",
                    codePassation.c_str(), ordrePassation, modeTeleportation ? "teleportation" : "glissement");
    }
    if (!circuitTermine) {
        std::printf("Poste actif 1/%zu : %s (%d s)\n", postes.size(), postes[0].nom.c_str(), postes[0].duree);
    }

    bool chronoDemarre = false;
    bool chronoEnregistre = false;
    auto debutPassation = std::chrono::steady_clock::now();
    auto debutPoste = debutPassation;
    double tempsPostes[6] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
    int contactsPassation = 0;
    int teleportsRefusesPassation = 0;
    bool etaitBloque = false;

    std::string dernierTitre = TitreFenetre(modeTeleportation, modePassation, codePassation, chronoDemarre,
                                            modeReamenagement, etat, objetTenu, postes, posteActif,
                                            circuitTermine, minuteur, tete.ecart);
    fenetre.SetTitle(NkString(dernierTitre.c_str()));

    std::vector<double> intervalles;
    std::vector<double> rendu;
    std::vector<double> gpuMesures;
    intervalles.reserve(IMAGES_MESUREES);
    rendu.reserve(IMAGES_MESUREES);
    gpuMesures.reserve(IMAGES_MESUREES);
    auto precedent = std::chrono::steady_clock::now();
    auto dernierPas = precedent;

    Clavier clavier;
    unsigned image = 0;
    bool mesuresEcrites = false;
    bool tourne = true;

    while (tourne && fenetre.IsValid()) {
        bool demandeTeleportation = false;
        bool demandeValidationPoste = false;
        bool demandeReordonnement = false;
        bool demandeSaisie = false;
        bool demandeEnregistrer = false;
        bool demandeRecharger = false;
        bool rotationEffectuee = false;

        NkEvent* ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) {
                tourne = false;
            } else if (auto* kp = ev->As<NkKeyPressEvent>()) {
                const NkKey k = kp->GetKey();
                if (k == NkKey::NK_ESCAPE) {
                    tourne = false;
                } else if (k == NkKey::NK_W || k == NkKey::NK_UP) {
                    clavier.avant = true;
                } else if (k == NkKey::NK_S || k == NkKey::NK_DOWN) {
                    clavier.arriere = true;
                } else if (k == NkKey::NK_A) {
                    clavier.gauche = true;
                } else if (k == NkKey::NK_D) {
                    clavier.droite = true;
                } else if (k == NkKey::NK_LEFT || k == NkKey::NK_Q) {
                    tete.lacet += CRAN_ROTATION;
                    rotationEffectuee = true;
                } else if (k == NkKey::NK_RIGHT || k == NkKey::NK_E) {
                    tete.lacet -= CRAN_ROTATION;
                    rotationEffectuee = true;
                } else if (k == NkKey::NK_R) {
                    tete.tangage = salle::Borner(tete.tangage + PAS_TANGAGE, -75.f * PI_RAD / 180.f, 60.f * PI_RAD / 180.f);
                } else if (k == NkKey::NK_F) {
                    tete.tangage = salle::Borner(tete.tangage - PAS_TANGAGE, -75.f * PI_RAD / 180.f, 60.f * PI_RAD / 180.f);
                } else if (!modePassation && (k == NkKey::NK_M || k == NkKey::NK_SEMICOLON || k == NkKey::NK_TAB)) {
                    modeTeleportation = !modeTeleportation;
                    if (modeTeleportation && tete.tangage > -15.f * PI_RAD / 180.f) {
                        tete.tangage = -25.f * PI_RAD / 180.f;
                    }
                    std::printf("Mode de deplacement : %s\n", modeTeleportation ? "teleportation" : "glissement continu");
                } else if (k == NkKey::NK_SPACE || k == NkKey::NK_T) {
                    demandeTeleportation = true;
                } else if (!modePassation && (k == NkKey::NK_ENTER || k == NkKey::NK_NUMPAD_ENTER)) {
                    demandeValidationPoste = true;
                } else if (!modePassation && k == NkKey::NK_O) {
                    demandeReordonnement = true;
                } else if (!modePassation && k == NkKey::NK_G) {
                    demandeSaisie = true;
                } else if (!modePassation && k == NkKey::NK_P) {
                    modeReamenagement = !modeReamenagement;
                    std::printf("Mode reamenagement : %s\n", modeReamenagement ? "actif (appareils fixes saisissables)" : "inactif (halteres seuls)");
                } else if (!modePassation && (k == NkKey::NK_K || k == NkKey::NK_F5)) {
                    demandeEnregistrer = true;
                } else if (!modePassation && (k == NkKey::NK_L || k == NkKey::NK_F9)) {
                    demandeRecharger = true;
                } else if (k == NkKey::NK_MINUS) {
                    tete.ecart = salle::Borner(tete.ecart - 0.001f, 0.050f, 0.075f);
                    std::printf("Ecart interpupillaire : %.1f mm\n", tete.ecart * 1000.f);
                } else if (k == NkKey::NK_EQUALS) {
                    tete.ecart = salle::Borner(tete.ecart + 0.001f, 0.050f, 0.075f);
                    std::printf("Ecart interpupillaire : %.1f mm\n", tete.ecart * 1000.f);
                }
            } else if (auto* kr = ev->As<NkKeyReleaseEvent>()) {
                const NkKey k = kr->GetKey();
                if (k == NkKey::NK_W || k == NkKey::NK_UP) {
                    clavier.avant = false;
                } else if (k == NkKey::NK_S || k == NkKey::NK_DOWN) {
                    clavier.arriere = false;
                } else if (k == NkKey::NK_A) {
                    clavier.gauche = false;
                } else if (k == NkKey::NK_D) {
                    clavier.droite = false;
                }
            }
        }
        if (!tourne) {
            break;
        }

        const auto debutBoucle = std::chrono::steady_clock::now();
        double dt = std::chrono::duration<double>(debutBoucle - dernierPas).count();
        dernierPas = debutBoucle;
        if (dt < 0.0) {
            dt = 0.0;
        }
        if (dt > 0.1) {
            dt = 0.1;
        }

        const NkVec3f regard = tete.Regard();
        bool afficherCurseurTeleport = false;
        NkVec3f posCurseurTeleport = { 0.f, 0.015f, 0.f };
        NkVec3f teinteCurseurTeleport = { 0.9f, 0.15f, 0.15f };
        bool mouvementEffectue = rotationEffectuee;

        if (!modeTeleportation) {
            salle::Axes axes;
            if (clavier.avant) {
                axes.avant += 1.f;
            }
            if (clavier.arriere) {
                axes.avant -= 1.f;
            }
            if (clavier.droite) {
                axes.cote += 1.f;
            }
            if (clavier.gauche) {
                axes.cote -= 1.f;
            }
            const float normeAxes = std::sqrt(axes.avant * axes.avant + axes.cote * axes.cote);
            const salle::Point avant = { tete.position.x, tete.position.y, tete.position.z };
            const salle::Point apres = salle::Glisser(avant, tete.lacet, axes, vitesseGlissement, (float)dt,
                                                      limites, obstacles, RAYON_JOUEUR);
            tete.position = { apres.x, apres.y, apres.z };
            const float distParcourue = std::sqrt((apres.x - avant.x) * (apres.x - avant.x) +
                                                  (apres.z - avant.z) * (apres.z - avant.z));
            if (distParcourue > 1e-4f) {
                mouvementEffectue = true;
            }
            if (modePassation && !circuitTermine) {
                if (normeAxes > 1e-6f && dt > 0.0) {
                    const float facteur = normeAxes > 1.f ? 1.f : normeAxes;
                    const float distDemandee = vitesseGlissement * (float)dt * facteur;
                    const bool bloque = (distDemandee > 1e-4f) && (distParcourue < 0.5f * distDemandee);
                    if (bloque && !etaitBloque) {
                        ++contactsPassation;
                    }
                    etaitBloque = bloque;
                } else {
                    etaitBloque = false;
                }
            }
        } else {
            const salle::Point pos = { tete.position.x, tete.position.y, tete.position.z };
            const salle::Point dir = { regard.x, regard.y, regard.z };
            const salle::Resultat res = salle::Teleporter(pos, dir, PORTEE_TELEPORTATION, limites, obstacles, RAYON_JOUEUR);
            if (res.ok) {
                afficherCurseurTeleport = true;
                posCurseurTeleport = { res.destination.x, 0.015f, res.destination.z };
                teinteCurseurTeleport = { 0.10f, 0.90f, 0.35f };
            } else if (regard.y < -0.05f && tete.position.y > 0.f) {
                const float tSol = -tete.position.y / regard.y;
                float hx = tete.position.x + regard.x * tSol;
                float hz = tete.position.z + regard.z * tSol;
                const float dist = std::sqrt((hx - tete.position.x) * (hx - tete.position.x) +
                                             (hz - tete.position.z) * (hz - tete.position.z));
                if (dist > PORTEE_TELEPORTATION && dist > 1e-4f) {
                    const float ratio = PORTEE_TELEPORTATION / dist;
                    hx = tete.position.x + (hx - tete.position.x) * ratio;
                    hz = tete.position.z + (hz - tete.position.z) * ratio;
                }
                afficherCurseurTeleport = true;
                posCurseurTeleport = { hx, 0.015f, hz };
                teinteCurseurTeleport = { 0.90f, 0.15f, 0.15f };
            }
            if (demandeTeleportation) {
                if (res.ok) {
                    tete.position = { res.destination.x, res.destination.y, res.destination.z };
                    mouvementEffectue = true;
                    std::printf("Teleportation vers (%.2f, %.2f)\n", tete.position.x, tete.position.z);
                } else {
                    if (modePassation && !circuitTermine) {
                        ++teleportsRefusesPassation;
                    }
                    std::printf("Teleportation refusee (visez le sol libre avec F/R dans la salle)\n");
                }
            }
        }

        if (modePassation && !chronoDemarre && !circuitTermine && mouvementEffectue) {
            chronoDemarre = true;
            debutPassation = std::chrono::steady_clock::now();
            debutPoste = debutPassation;
            std::printf("Chrono passation demarre\n");
        }

        if (demandeSaisie) {
            if (objetTenu < 0) {
                const int trouve = piece::ChercherObjetSaisissable(
                    etat, tete.position.x, tete.position.y, tete.position.z,
                    regard.x, regard.y, regard.z, DISTANCE_SAISIE, modeReamenagement);
                if (trouve >= 0) {
                    objetTenu = trouve;
                    ReconstruireScene();
                    std::printf("Objet saisi : %s\n", etat.objets[(size_t)objetTenu].nom.c_str());
                } else {
                    std::printf("Aucun objet saisissable devant vous\n");
                }
            } else {
                const float cibleX = tete.position.x - std::sin(tete.lacet) * DISTANCE_TENUE;
                const float cibleZ = tete.position.z - std::cos(tete.lacet) * DISTANCE_TENUE;
                const size_t idx = (size_t)objetTenu;
                if (piece::PoserObjet(etat, idx, cibleX, cibleZ)) {
                    const piece::ObjetPiece& pose = etat.objets[idx];
                    std::printf("Objet pose : %s en (%.2f, %.2f, y=%.2f)\n",
                                pose.nom.c_str(), pose.x, pose.z, pose.yBas);
                    objetTenu = -1;
                    ReconstruireScene();
                }
            }
        }

        if (demandeEnregistrer) {
            if (objetTenu >= 0) {
                std::printf("Posez l'objet avant d'enregistrer l'arrangement\n");
            } else if (piece::EnregistrerPiece(cheminArrangement, etat)) {
                std::printf("Arrangement enregistre dans %s\n", cheminArrangement.c_str());
            } else {
                std::printf("Echec de l'enregistrement dans %s\n", cheminArrangement.c_str());
            }
        }

        if (demandeRecharger) {
            piece::EtatPiece etatRelu;
            if (piece::ChargerPiece(cheminArrangement, etatRelu)) {
                etat = etatRelu;
                objetTenu = -1;
                ReconstruireScene();
                std::printf("Arrangement recharge depuis %s\n", cheminArrangement.c_str());
            } else {
                std::printf("Echec du rechargement depuis %s\n", cheminArrangement.c_str());
            }
        }

        if (demandeReordonnement && circuitCharge && circuit.Taille() >= 2) {
            const size_t suivant = (posteActif + 1) % circuit.Taille();
            if (circuit.Deplacer(posteActif, suivant)) {
                circuit.Enregistrer(cheminCircuit);
                postes = circuit.Postes();
                minuteur = Minuteur{};
                derniereSecondeAffichee = -1;
                ++revisionPanneaux;
                objetsTous = ConvertirObjets(etat, -1);
                panneaux = GenererPanneaux(postes, objetsTous, flip, revisionPanneaux);
                ReconstruireScene();
                std::printf("Ordre du circuit mis a jour et enregistre dans %s\n", cheminCircuit.c_str());
                if (!circuitTermine) {
                    std::printf("Poste actif %zu/%zu : %s (%d s)\n", posteActif + 1, postes.size(),
                                postes[posteActif].nom.c_str(), postes[posteActif].duree);
                }
            }
        }

        if (!circuitTermine && posteActif < postes.size()) {
            const piece::ObjetPiece* cible = ChercherObjetPiece(etat, postes[posteActif].nom);
            bool valide = false;
            if (modePassation) {
                if (cible && chronoDemarre) {
                    const NkVec3f centreCible = { cible->x, cible->yBas + cible->hauteur * 0.5f, cible->z };
                    const float d = DistanceHorizontale(tete.position, centreCible);
                    if (d <= DISTANCE_POSTE) {
                        valide = true;
                    }
                }
            } else {
                if (cible && !minuteur.Actif()) {
                    const NkVec3f centreCible = { cible->x, cible->yBas + cible->hauteur * 0.5f, cible->z };
                    const float d = DistanceHorizontale(tete.position, centreCible);
                    if (d <= DISTANCE_POSTE) {
                        if (minuteur.Demarrer((double)postes[posteActif].duree)) {
                            derniereSecondeAffichee = postes[posteActif].duree;
                            std::printf("Arrivee au poste %zu (%s) : minuteur demarre (%d s)\n",
                                        posteActif + 1, postes[posteActif].nom.c_str(), postes[posteActif].duree);
                        }
                    }
                }
                if (minuteur.Actif()) {
                    minuteur.Avancer(dt);
                    const int sec = (int)std::ceil(minuteur.Restant());
                    if (sec != derniereSecondeAffichee) {
                        derniereSecondeAffichee = sec;
                        std::printf("Poste %zu (%s) : %d s restantes\n", posteActif + 1, postes[posteActif].nom.c_str(), sec);
                    }
                }
                if (minuteur.Termine() || demandeValidationPoste) {
                    valide = true;
                }
            }

            if (valide) {
                if (modePassation && posteActif < 6) {
                    const auto maintenantPoste = std::chrono::steady_clock::now();
                    tempsPostes[posteActif] = std::chrono::duration<double>(maintenantPoste - debutPoste).count();
                    debutPoste = maintenantPoste;
                    std::printf("Poste %zu (%s) valide en %.2f s\n",
                                posteActif + 1, postes[posteActif].nom.c_str(), tempsPostes[posteActif]);
                } else {
                    std::printf("Poste %zu (%s) termine\n", posteActif + 1, postes[posteActif].nom.c_str());
                }
                ++posteActif;
                minuteur = Minuteur{};
                derniereSecondeAffichee = -1;
                if (posteActif >= postes.size()) {
                    circuitTermine = true;
                    std::printf("Circuit de %zu postes termine\n", postes.size());
                    if (modePassation && !chronoEnregistre) {
                        chronoEnregistre = true;
                        const double tempsTotal = std::chrono::duration<double>(
                            std::chrono::steady_clock::now() - debutPassation).count();
                        EnregistrerChronoPassation(cheminChrono, codePassation, ordrePassation, modeTeleportation,
                                                   tempsTotal, tempsPostes, contactsPassation, teleportsRefusesPassation);
                    }
                } else {
                    MettreAJourPositionBip(postes, etat, posteActif, voixBip);
                    std::printf("Poste suivant %zu/%zu : %s (%d s)\n",
                                posteActif + 1, postes.size(), postes[posteActif].nom.c_str(), postes[posteActif].duree);
                    if (sonActif) {
                        audio::AudioEngine::Instance().Play(bip, voixBip);
                        dernierBip = std::chrono::steady_clock::now();
                    }
                }
                MettreAJourPoteaux(scenes, panneaux, indicesPoteaux, nbYeux, posteActif, circuitTermine);
            }
        }

        if (sonActif) {
            audio::AudioEngine& son = audio::AudioEngine::Instance();
            son.SetListenerPosition(tete.position.x, tete.position.y, tete.position.z);
            son.SetListenerOrientation(regard.x, regard.y, regard.z, 0.f, 1.f, 0.f);
            if (!circuitTermine && std::chrono::steady_clock::now() - dernierBip >= std::chrono::seconds(1)) {
                son.Play(bip, voixBip);
                dernierBip = std::chrono::steady_clock::now();
            }
        }

        const std::string titreCourant = TitreFenetre(modeTeleportation, modePassation, codePassation, chronoDemarre,
                                                      modeReamenagement, etat, objetTenu, postes, posteActif,
                                                      circuitTermine, minuteur, tete.ecart);
        if (titreCourant != dernierTitre) {
            dernierTitre = titreCourant;
            fenetre.SetTitle(NkString(titreCourant.c_str()));
        }

        if (rEcran->BeginFrame()) {
            const auto debutRendu = std::chrono::steady_clock::now();
            NkICommandBuffer* cmd = rEcran->GetCmd();
            double sommeGpuImage = 0.0;
            bool gpuImageValide = true;
            for (int i = 0; i < nbYeux; ++i) {
                NkRender3D* r3d = rendus[i]->GetRender3D();
                if (!optim || synchroRendu[i]) {
                    rendus[i]->FlushGraphRebuilds();
                }
                r3d->ResetFrame();
                if (!optim || synchroRendu[i]) {
                    if (auto* mc = rendus[i]->GetMaterialCollection()) {
                        mc->Upload();
                    }
                    synchroRendu[i] = false;
                }

                const int cote = (nbYeux == 1) ? 0 : (i == 0 ? -1 : 1);
                const NkVec3f oeil = tete.Oeil(cote);
                NkCamera3DData cd;
                cd.position = oeil;
                cd.target = { oeil.x + regard.x, oeil.y + regard.y, oeil.z + regard.z };
                cd.up = { 0.f, 1.f, 0.f };
                cd.fovY = 70.f;
                cd.aspect = (float)L / (float)H;
                cd.nearPlane = 0.05f;
                cd.farPlane = 100.f;
                NkSceneContext sctx;
                sctx.camera = NkCamera3D(cd);
                sctx.time = (float)image / 60.f;
                r3d->SetIBLStrength(0.35f);
                sctx.lights.PushBack(Soleil());
                r3d->BeginScene(sctx);
                for (const NkDrawCall3D& o : scenes[i]) {
                    r3d->Submit(o);
                }
                if (objetTenu >= 0 && (size_t)objetTenu < etat.objets.size()) {
                    const piece::ObjetPiece& tenu = etat.objets[(size_t)objetTenu];
                    const float hx = tete.position.x - std::sin(tete.lacet) * DISTANCE_TENUE;
                    const float hz = tete.position.z - std::cos(tete.lacet) * DISTANCE_TENUE;
                    const float hy = tenu.mobile ? 1.0f : (tenu.hauteur * 0.5f);
                    const NkMeshHandle cube = rendus[i]->GetMeshSystem()->GetCube();
                    r3d->Submit(Pave(cube, { hx, hy, hz }, { tenu.largeur, tenu.hauteur, tenu.profondeur },
                                     { tenu.r / 255.f, tenu.g / 255.f, tenu.b / 255.f }, false));
                }
                if (afficherCurseurTeleport) {
                    const NkMeshHandle cube = rendus[i]->GetMeshSystem()->GetCube();
                    r3d->Submit(Pave(cube, posCurseurTeleport, { 0.36f, 0.03f, 0.36f }, teinteCurseurTeleport, false));
                }
                if (auto* graph = rendus[i]->GetRenderGraph()) {
                    graph->Execute(cmd);
                }
                const NkRendererStats& st = rendus[i]->GetStats();
                if (st.gpuTimeValid) {
                    sommeGpuImage += (double)st.gpuTimeMs;
                } else {
                    gpuImageValide = false;
                }
            }
            if (auto* r2d = rEcran->GetRender2D()) {
                if (nbYeux == 1) {
                    r2d->DrawImage(cibles[0]->GetColorResult(), { 320.f, 0.f, (float)L, (float)H });
                } else {
                    r2d->DrawImage(cibles[0]->GetColorResult(), { 0.f, 0.f, (float)L, (float)H });
                    r2d->DrawImage(cibles[1]->GetColorResult(), { (float)L, 0.f, (float)L, (float)H });
                }
            }
            const auto finRendu = std::chrono::steady_clock::now();
            rEcran->Present();
            rEcran->EndFrame();

            ++image;
            const auto maintenant = std::chrono::steady_clock::now();
            if (image > IMAGES_ECHAUFFEMENT && intervalles.size() < IMAGES_MESUREES) {
                intervalles.push_back(std::chrono::duration<double, std::milli>(maintenant - precedent).count());
                rendu.push_back(std::chrono::duration<double, std::milli>(finRendu - debutRendu).count());
                if (gpuImageValide) {
                    gpuMesures.push_back(sommeGpuImage);
                }
            }
            precedent = maintenant;

            if (image == IMAGES_ECHAUFFEMENT) {
                cibles[0]->Capture("capture_oeil_gauche.png");
                if (nbYeux == 2) {
                    cibles[1]->Capture("capture_oeil_droit.png");
                }
            }

            if (!mesuresEcrites && intervalles.size() >= IMAGES_MESUREES) {
                mesuresEcrites = true;
                const Stats a = Calculer(intervalles);
                const Stats b = Calculer(rendu);
                std::string texteMesures = Fmt(
                    "Application complete, %d oeil(s) de %d x %d, backend %s, VSync %s, optimisation %s, ecart interpupillaire %.1f mm.\n"
                    "Images mesurees : %zu (apres %u images d'echauffement), %zu objets, %zu panneaux, son %s.\n"
                    "\nIntervalle entre deux images (inclut Present et l'attente de l'affichage) :\n"
                    "  moyenne %.3f ms, mediane %.3f ms, plus longue %.3f ms, au-dessus de %.1f ms : %d\n"
                    "\nTemps de construction et d'execution (avant Present, cote processeur) :\n"
                    "  moyenne %.3f ms, mediane %.3f ms, plus longue %.3f ms, au-dessus de %.1f ms : %d\n",
                    nbYeux, L, H, nomBackend, sansVsync ? "desactive" : "actif", optim ? "active" : "desactivee",
                    tete.ecart * 1000.f, intervalles.size(), IMAGES_ECHAUFFEMENT, etat.objets.size(),
                    panneaux.size(), sonActif ? "actif" : "coupe",
                    a.moyenne, a.mediane, a.pire, BUDGET_MS, a.depassements,
                    b.moyenne, b.mediane, b.pire, BUDGET_MS, b.depassements);
                if (!gpuMesures.empty()) {
                    const Stats g = Calculer(gpuMesures);
                    texteMesures += Fmt(
                        "\nTemps GPU (NkRendererStats, %zu images valides) :\n"
                        "  moyenne %.3f ms, mediane %.3f ms, plus longue %.3f ms, au-dessus de %.1f ms : %d\n",
                        gpuMesures.size(), g.moyenne, g.mediane, g.pire, BUDGET_MS, g.depassements);
                } else {
                    texteMesures += "\nTemps GPU (NkRendererStats) : non rapporte par ce backend.\n";
                }
                EcrireTexte(fichierMesures, texteMesures);
                std::printf("Mesures ecrites dans %s\n", fichierMesures);
                if (!garder) {
                    tourne = false;
                }
            }
        }
    }

    if (sonActif) {
        audio::AudioEngine::Instance().Shutdown();
    }
    audio::AudioLoader::Free(bip);
    for (int i = 0; i < nbYeux; ++i) {
        NkRenderer::Destroy(rendus[i]);
    }
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 0;
}
