#include "GameOverBackdrop.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPaintEvent>
#include <QRandomGenerator>
#include <QtMath>

#include <array>

namespace {
double randomUnit() {
    return QRandomGenerator::global()->bounded(10000) / 10000.0;
}
}

GameOverBackdrop::GameOverBackdrop(QWidget* parent) : QWidget(parent) {
    setObjectName("resultPage");
    setAttribute(Qt::WA_OpaquePaintEvent);
    animation_.setInterval(33); // Mek vayrkyanum mot 30 kadr e tarmacvum.
    connect(&animation_, &QTimer::timeout, this, [this] {
        advanceConfetti();
        update();
    });
}

void GameOverBackdrop::setCelebration(bool enabled) {
    celebrating_ = enabled;
    if (enabled) {
        resetConfetti();
        animation_.start();
    } else {
        animation_.stop();
        confetti_.clear();
    }
    update();
}

void GameOverBackdrop::resetConfetti() {
    confetti_.clear();
    confetti_.reserve(140);
    for (int i = 0; i < 140; ++i) {
        Confetti c;
        // Konfetin ynknum e dzax ev aj ezrerov, vorpeszi texty hesht kardacvi.
        c.x = (i % 2 == 0 ? 0.02 : 0.80) + randomUnit() * 0.18;
        c.y = randomUnit() * 1.15 - 0.15;
        c.speed = 0.004 + randomUnit() * 0.008;
        c.drift = (randomUnit() - 0.5) * 0.002;
        c.size = 3.0 + randomUnit() * 7.0;
        c.color = i % 5;
        confetti_.push_back(c);
    }
}

void GameOverBackdrop::advanceConfetti() {
    for (auto& c : confetti_) {
        c.y += c.speed;
        c.x += c.drift;
        if (c.y > 1.04) {
            c.y = -0.06 - randomUnit() * 0.25;
            c.x = (c.color % 2 == 0 ? 0.02 : 0.80) + randomUnit() * 0.18;
        }
    }
}

void GameOverBackdrop::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QLinearGradient gradient(0, 0, width(), height());
    gradient.setColorAt(0.0, QColor("#0B1323"));
    gradient.setColorAt(0.5, QColor("#15253C"));
    gradient.setColorAt(1.0, QColor("#09131E"));
    painter.fillRect(rect(), gradient);

    // Shakhmatayin temayov namr fonayin patkerner.
    painter.setPen(QColor(232, 199, 130, 22));
    painter.setFont(QFont("Segoe UI Symbol", qMax(115, height() / 3)));
    painter.drawText(QRect(10, height() / 4, width() / 3, height() / 2),
                     Qt::AlignLeft | Qt::AlignVCenter, QString::fromUtf8("♞"));
    painter.drawText(QRect(width() * 2 / 3, height() / 4, width() / 3 - 10, height() / 2),
                     Qt::AlignRight | Qt::AlignVCenter, QString::fromUtf8("♛"));

    if (!celebrating_) return;

    static const std::array<QColor, 5> colors{{
        QColor("#E8C782"), QColor("#73D6B6"), QColor("#F7F2E8"),
        QColor("#F1A87E"), QColor("#B4E3FF")
    }};
    painter.setPen(Qt::NoPen);
    for (const auto& c : confetti_) {
        const double px = c.x * width();
        const double py = c.y * height();
        painter.save();
        painter.translate(px, py);
        painter.rotate(35.0 * qSin(c.y * 12.0 + c.color));
        painter.setBrush(colors[static_cast<std::size_t>(c.color)]);
        if (c.color % 3 == 0) {
            painter.drawEllipse(QRectF(-c.size / 2, -c.size / 2, c.size, c.size));
        } else {
            painter.drawRoundedRect(QRectF(-c.size / 2, -c.size / 2, c.size, c.size * 1.5), 1.2, 1.2);
        }
        painter.restore();
    }
}
