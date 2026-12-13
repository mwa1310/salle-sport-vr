#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <vector>

int main() {
    const int largeur = 1920;
    const int hauteur = 1080;
    const int canaux = 4;
    const int images = 1000;
    const double seuilMs = 11.1;

    std::vector<std::uint8_t> tampon(static_cast<size_t>(largeur) * hauteur * canaux);
    std::vector<double> durees;
    durees.reserve(images);

    for (int i = 0; i < images; ++i) {
        const auto debut = std::chrono::steady_clock::now();
        std::fill(tampon.begin(), tampon.end(), static_cast<std::uint8_t>(i & 0xFF));
        const auto fin = std::chrono::steady_clock::now();
        durees.push_back(std::chrono::duration<double, std::milli>(fin - debut).count());
    }

    double somme = 0.0;
    int audessus = 0;
    int pire = 0;
    for (int i = 0; i < images; ++i) {
        somme += durees[i];
        if (durees[i] > seuilMs) ++audessus;
        if (durees[i] > durees[pire]) pire = i;
    }
    std::vector<double> triees = durees;
    std::sort(triees.begin(), triees.end());
    const double mediane = (triees[images / 2 - 1] + triees[images / 2]) * 0.5;

    std::printf("Image moyenne : %.3f ms\n", somme / images);
    std::printf("Mediane : %.3f ms\n", mediane);
    std::printf("Image la plus longue : %.3f ms (image numero %d)\n", durees[pire], pire + 1);
    std::printf("Images au-dessus de %.1f ms : %d\n", seuilMs, audessus);
    return 0;
}
