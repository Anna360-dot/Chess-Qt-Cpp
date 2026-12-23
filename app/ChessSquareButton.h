#pragma once

#include "GamePieces.h"
#include <QPushButton>
#include <QString>

class QPaintEvent;

// Nkarum e taxtaki arandzin vandaky, qary ev tuylatrvogh qayleri ketery,
// yntrvats vandaky, shakhi zghushacumy ev verjin qayli yndgcumy.
class ChessSquareButton : public QPushButton {
public:
    ChessSquareButton();
    void setSquare(Piece piece, bool light, bool selected, bool last,
                   bool possible, bool hint, bool checkedKing, int theme,
                   QString coordinate);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    Piece piece_{};
    bool light_=true, selected_=false, last_=false, possible_=false;
    bool hint_=false, checkedKing_=false;
    int theme_=0;
    QString coordinate_;
};
