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
#include <cstdarg>
#include <utility>
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKEvent/NkMouseEvent.h"
#include "NKEvent/NkKeyboardEvent.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Materials/NkMaterialCollection.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

using namespace nkentseu;
using namespace nkentseu::renderer;

static const int L = 640, H = 720;          
static const double BUDGET_MS = 11.1;      
static const unsigned IMAGES_ECHAUFFEMENT = 30;
static const unsigned IMAGES_MESUREES = 600;
static const float PI_RAD = 3.14159265f;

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
    return v ? (float)std::atof(v) : defaut;
}

//  La salle

struct Salle { float largeur = 6.f, longueur = 8.f, hauteur = 3.f; };

struct Objet {
    std::string nom;
    NkVec3f centre, taille, teinte;
};

static FILE* OuvrirSalle(std::string& chemin) {
    const char* env = std::getenv("SALLE");
    const std::string essais[] = {
        env ? env : "", "src/piece/salle.txt", "../src/piece/salle.txt",
        "../../src/piece/salle.txt", "../salle-sport-vr/src/piece/salle.txt"
    };
    for (const std::string& e : essais) {
        if (e.empty()) continue;
        if (FILE* f = std::fopen(e.c_str(), "rb")) { chemin = e; return f; }
    }
    return nullptr;
}

static bool ChargerSalle(Salle& salle, std::vector<Objet>& objets, std::string& chemin) {
    FILE* f = OuvrirSalle(chemin);
    if (!f) return false;
    char ligne[512];
    while (std::fgets(ligne, sizeof(ligne), f)) {
        if (ligne[0] == '#' || ligne[0] == '\n' || ligne[0] == '\r') continue;
        float a, b, c, d, e, g;
        int r, v, bl;
        char nom[128];
        if (std::sscanf(ligne, "salle %f %f %f", &a, &b, &c) == 3) {
            salle.largeur = a / 100.f;
            salle.longueur = b / 100.f;
            salle.hauteur = c / 100.f;
        } else if (std::sscanf(ligne, "objet %127s %f %f %f %f %f %d %d %d", nom, &a, &b, &c, &d, &e, &r, &v, &bl) == 9) {
            g = d / 100.f; 
            Objet o;
            o.nom = nom;
            o.taille = { c / 100.f, g, e / 100.f };
            o.centre = { a / 100.f, g * 0.5f, b / 100.f };
            o.teinte = { r / 255.f, v / 255.f, bl / 255.f };
            objets.push_back(o);
        }
    }
    std::fclose(f);
    return true;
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

static std::vector<NkDrawCall3D> ConstruireSalle(NkMeshSystem* meshes, const Salle& s, const std::vector<Objet>& objets) {
    const NkMeshHandle cube = meshes->GetCube();
    const float E = 0.1f;  
    const NkVec3f mur = { 0.72f, 0.70f, 0.66f };
    const NkVec3f clair = { 0.85f, 0.85f, 0.85f };
    std::vector<NkDrawCall3D> v;

    NkDrawCall3D sol;
    sol.mesh = meshes->GetPlane();
    sol.transform = NkMat4f::Translate({ 0.f, 0.f, 0.f }) * NkMat4f::Scale({ s.largeur, 1.f, s.longueur });
    sol.tint = { 0.45f, 0.40f, 0.35f };
    sol.castShadow = false;
    sol.aabb.min = { -s.largeur * 0.5f, -0.01f, -s.longueur * 0.5f };
    sol.aabb.max = {  s.largeur * 0.5f,  0.01f,  s.longueur * 0.5f };
    v.push_back(sol);

    const float zm = s.longueur * 0.5f + E * 0.5f, xm = s.largeur * 0.5f + E * 0.5f;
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

    for (const Objet& o : objets) v.push_back(Pave(cube, o.centre, o.taille, o.teinte));
    return v;
}

//  La tete

struct Tete {
    float lacet = 0.f, tangage = 0.f;
    NkVec3f position = { 0.f, 1.70f, 0.f };
    float ecart = 0.063f;  // ecart interpupillaire, en metres

    NkVec3f Regard() const {
        return { -std::sin(lacet) * std::cos(tangage), std::sin(tangage), -std::cos(lacet) * std::cos(tangage) };
    }
    NkVec3f Droite() const { return { std::cos(lacet), 0.f, -std::sin(lacet) }; }

    NkVec3f Oeil(int cote) const {
        const NkVec3f d = Droite();
        const float k = cote * ecart * 0.5f;
        return { position.x + d.x * k, position.y, position.z + d.z * k };
    }
};

//  Mesures

struct Stats { double moyenne = 0, mediane = 0, pire = 0; int depassements = 0; };

static Stats Calculer(std::vector<double> v) {
    Stats s;
    if (v.empty()) return s;
    double total = 0;
    for (double d : v) {
        total += d;
        if (d > s.pire) s.pire = d;
        if (d > BUDGET_MS) ++s.depassements;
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

int nkmain(const NkEntryState&) {
    Salle salle;
    std::vector<Objet> objets;
    std::string cheminSalle;
    const bool lu = ChargerSalle(salle, objets, cheminSalle);
    if (lu) std::printf("Salle lue dans %s (%zu objets)\n", cheminSalle.c_str(), objets.size());
    else std::printf("Fichier de salle introuvable, valeurs par defaut\n");
    
    Tete tete;
    tete.ecart = LireReel("IPD_MM", 63.f) / 1000.f;
    tete.lacet = LireReel("LACET_DEG", 0.f) * PI_RAD / 180.f;
    tete.tangage = LireReel("TANGAGE_DEG", -5.f) * PI_RAD / 180.f;
    tete.position = { 0.f, 1.70f, salle.longueur * 0.5f - 0.8f };
    const bool garder = std::getenv("GARDER") != nullptr;

    NkWindowConfig cfgFenetre;
    cfgFenetre.title = "Salle de sport";
    cfgFenetre.width = 1280;
    cfgFenetre.height = 720;
    NkWindow fenetre(cfgFenetre);
    if (!fenetre.IsValid()) return 1;

    NkDeviceInitInfo devInit{};
    devInit.surface = fenetre.GetSurfaceDesc();
    devInit.width = fenetre.GetSize().x;
    devInit.height = fenetre.GetSize().y;
    NkIDevice* device = NkDeviceFactory::CreateAutoDetect(devInit);
    if (!device) return 1;

    NkRenderer* rEcran = NkRenderer::Create(device, NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height));
    if (!rEcran || !rEcran->Initialize()) return 1;

    NkOffscreenTarget* cibles[2] = { nullptr, nullptr };
    NkRenderer* rendus[2] = { nullptr, nullptr };
    std::vector<NkDrawCall3D> scenes[2];
    for (int i = 0; i < 2; ++i) {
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
        if (!cibles[i]) return 1;

        NkRendererConfig cfgSalle = NkRendererConfig::ForGame(devInit.api, L, H);
        cfgSalle.Disable(NK_SS_RENDER2D);
        cfgSalle.Disable(NK_SS_TEXT);
        cfgSalle.Disable(NK_SS_OVERLAY);
        cfgSalle.Enable(NK_SS_OFFSCREEN);
        rendus[i] = NkRenderer::Create(device, cfgSalle);
        if (!rendus[i] || !rendus[i]->Initialize()) return 1;
        rendus[i]->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cibles[i]->GetColorResult()));
        rendus[i]->SetRenderSizeOverride(L, H);
        scenes[i] = ConstruireSalle(rendus[i]->GetMeshSystem(), salle, objets);
    }

    const NkVec3f regard = tete.Regard();
    std::vector<double> intervalles, rendu;
    intervalles.reserve(IMAGES_MESUREES);
    rendu.reserve(IMAGES_MESUREES);
    auto precedent = std::chrono::steady_clock::now();

    unsigned image = 0;
    bool tourne = true;
    while (tourne && fenetre.IsValid()) {
        const auto debutImage = std::chrono::steady_clock::now();

        NkEvent* ev = nullptr;
        while (NkEvents().PollEvent(ev)) {
            if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
        }
        if (!tourne) break;

        if (rEcran->BeginFrame()) {
            const auto debutRendu = std::chrono::steady_clock::now();
            NkICommandBuffer* cmd = rEcran->GetCmd();
            for (int i = 0; i < 2; ++i) {
                NkRender3D* r3d = rendus[i]->GetRender3D();
                rendus[i]->FlushGraphRebuilds();
                r3d->ResetFrame();
                if (auto* mc = rendus[i]->GetMaterialCollection()) mc->Upload();

                const NkVec3f oeil = tete.Oeil(i == 0 ? -1 : 1);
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
                for (const NkDrawCall3D& o : scenes[i]) r3d->Submit(o);
                if (auto* graph = rendus[i]->GetRenderGraph()) graph->Execute(cmd);
            }
            if (auto* r2d = rEcran->GetRender2D()) {
                r2d->DrawImage(cibles[0]->GetColorResult(), { 0.f, 0.f, (float)L, (float)H });
                r2d->DrawImage(cibles[1]->GetColorResult(), { (float)L, 0.f, (float)L, (float)H });
            }
            const auto finRendu = std::chrono::steady_clock::now();
            rEcran->Present();
            rEcran->EndFrame();

            ++image;
            const auto maintenant = std::chrono::steady_clock::now();
            if (image > IMAGES_ECHAUFFEMENT && intervalles.size() < IMAGES_MESUREES) {
                intervalles.push_back(std::chrono::duration<double, std::milli>(maintenant - precedent).count());
                rendu.push_back(std::chrono::duration<double, std::milli>(finRendu - debutRendu).count());
            }
            precedent = maintenant;
            (void)debutImage;

            if (image == IMAGES_ECHAUFFEMENT) {
                cibles[0]->Capture("capture_oeil_gauche.png");
                cibles[1]->Capture("capture_oeil_droit.png");
            }

            if (intervalles.size() >= IMAGES_MESUREES) {
                const Stats a = Calculer(intervalles), b = Calculer(rendu);
                EcrireTexte("mesures_image.txt", Fmt(
                    "Application complete, deux yeux, chacun %d x %d, ecart interpupillaire %.1f mm.\n"
                    "Images mesurees : %zu (apres %u images d'echauffement), %zu objets dans la salle.\n"
                    "\nIntervalle entre deux images (inclut Present et l'attente de l'affichage) :\n"
                    "  moyenne %.3f ms, mediane %.3f ms, plus longue %.3f ms, au-dessus de %.1f ms : %d\n"
                    "\nTemps de construction et d'execution des deux yeux (avant Present) :\n"
                    "  moyenne %.3f ms, mediane %.3f ms, plus longue %.3f ms, au-dessus de %.1f ms : %d\n",
                    L, H, tete.ecart * 1000.f, intervalles.size(), IMAGES_ECHAUFFEMENT, objets.size(),
                    a.moyenne, a.mediane, a.pire, BUDGET_MS, a.depassements,
                    b.moyenne, b.mediane, b.pire, BUDGET_MS, b.depassements));
                std::printf("Mesures ecrites dans mesures_image.txt\n");
                if (!garder) tourne = false;
            }
        }
    }

    NkRenderer::Destroy(rendus[0]);
    NkRenderer::Destroy(rendus[1]);
    NkRenderer::Destroy(rEcran);
    NkDeviceFactory::Destroy(device);
    return 0;
}
