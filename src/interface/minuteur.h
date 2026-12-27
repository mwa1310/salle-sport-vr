#pragma once

class Minuteur {
public:
    bool Demarrer(double secondes) {
        if (secondes <= 0.0) return false;
        restant_ = secondes;
        actif_ = true;
        termine_ = false;
        return true;
    }

    bool Avancer(double dt) {
        if (!actif_ || dt < 0.0) return false;
        restant_ -= dt;
        if (restant_ <= 0.0) {
            restant_ = 0.0;
            actif_ = false;
            termine_ = true;
        }
        return true;
    }

    double Restant() const { return restant_; }
    bool Actif() const { return actif_; }
    bool Termine() const { return termine_; }

private:
    double restant_ = 0.0;
    bool actif_ = false;
    bool termine_ = false;
};
