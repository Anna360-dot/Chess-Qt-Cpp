#include "ChessSquareButton.h"
#include <QFont>
#include <QPaintEvent>
#include <QPainter>
#include <QPen>

namespace {
QString pieceGlyph(Piece p) {
    int n = 0;
    if (p.color == Color::White) {
        switch(p.piece) {
        case PieceType::King: n=0x2654; break;
        case PieceType::Queen: n=0x2655; break;
        case PieceType::Rook: n=0x2656; break;
        case PieceType::Bishop: n=0x2657; break;
        case PieceType::Knight: n=0x2658; break;
        case PieceType::Pawn: n=0x2659; break;
        case PieceType::None: break;
        }
    } else if (p.color == Color::Black) {
        switch(p.piece) {
        case PieceType::King: n=0x265A; break;
        case PieceType::Queen: n=0x265B; break;
        case PieceType::Rook: n=0x265C; break;
        case PieceType::Bishop: n=0x265D; break;
        case PieceType::Knight: n=0x265E; break;
        case PieceType::Pawn: n=0x265F; break;
        case PieceType::None: break;
        }
    }
    return n ? QString(QChar(static_cast<ushort>(n))) : QString();
}
} // Ananun namespace-i avart

ChessSquareButton::ChessSquareButton() {
    setFixedSize(74, 74);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setFlat(true);
}

void ChessSquareButton::setSquare(Piece piece, bool light, bool selected, bool last,
                                  bool possible, bool hint, bool checkedKing,
                                  int theme, QString coordinate) {
    piece_ = piece;
    light_ = light;
    selected_ = selected;
    last_ = last;
    possible_ = possible;
    hint_ = hint;
    checkedKing_ = checkedKing;
    theme_ = theme;
    coordinate_ = coordinate;
    update();
}

void ChessSquareButton::paintEvent(QPaintEvent*) {
    static const QColor lights[] = {QColor("#ead9bc"), QColor("#dce6f2"), QColor("#e7ead8"), QColor("#b1bbc8")};
    static const QColor darks[]  = {QColor("#967958"), QColor("#6684a5"), QColor("#718a67"), QColor("#526073")};
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QColor bg = light_ ? lights[theme_] : darks[theme_];
    if(last_) bg = light_ ? QColor("#d4c080") : QColor("#ac9651");
    if(hint_) bg = light_ ? QColor("#8ed9bc") : QColor("#398976");
    if(selected_) bg = QColor("#d8ac60");
    if(checkedKing_) bg = QColor("#c65a68");
    painter.fillRect(rect(), bg);
    if(underMouse()) painter.fillRect(rect(), QColor(255,255,255,22));
    if(possible_) {
        painter.setPen(Qt::NoPen);
        if(piece_.piece == PieceType::None) {
            painter.setBrush(QColor(23,83,68,115));
            painter.drawEllipse(QPoint(width()/2,height()/2), 11, 11);
        } else {
            painter.setBrush(Qt::NoBrush);
            painter.setPen(QPen(QColor(35,124,94,175),5));
            painter.drawEllipse(rect().adjusted(5,5,-5,-5));
        }
    }
    if(piece_.piece != PieceType::None) {
        QFont f("Segoe UI Symbol", 45);
        f.setBold(true);
        painter.setFont(f);
        const QString glyph = pieceGlyph(piece_);
        QRect glyphRect = rect().adjusted(0,-3,0,0);
        painter.setPen(piece_.color==Color::White ? QColor("#302e2b") : QColor("#f0e7d6"));
        painter.drawText(glyphRect.translated(1,2),Qt::AlignCenter,glyph);
        painter.setPen(piece_.color==Color::White ? QColor("#fffaf0") : QColor("#152031"));
        painter.drawText(glyphRect,Qt::AlignCenter,glyph);
    }
    if(!coordinate_.isEmpty()) {
        QFont f("Segoe UI",9,QFont::DemiBold);
        painter.setFont(f);
        painter.setPen(light_?QColor("#71583b"):QColor("#eee2cd"));
        painter.drawText(QRect(5,3,32,16),Qt::AlignLeft|Qt::AlignTop,coordinate_);
    }
}
