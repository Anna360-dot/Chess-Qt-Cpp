#pragma once

#include <QTimer>
#include <QWidget>
#include <QColor>
#include <vector>

// Nkarum e xaghi avarti fony ev haghtanaki depqum ynkogh konfetin.
// Partutyan ev voch-vokii depqum animacian anjatvac e, artqin patkerner petq chen.
class GameOverBackdrop final : public QWidget {
public:
    explicit GameOverBackdrop(QWidget* parent = nullptr);
    void setCelebration(bool enabled);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    struct Confetti {
        double x = 0.0;
        double y = 0.0;
        double speed = 0.0;
        double drift = 0.0;
        double size = 0.0;
        int color = 0;
    };

    void resetConfetti();
    void advanceConfetti();

    bool celebrating_ = false;
    QTimer animation_;
    std::vector<Confetti> confetti_;
};
