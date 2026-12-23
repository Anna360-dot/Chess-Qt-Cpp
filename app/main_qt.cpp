#include "ChessAI.h"
#include "AttackDetector.h"
#include "ChessNotation.h"
#include "MoveExecutor.h"
#include "Puzzles.h"
#include "ChessEducation.h"
#include "ChessHistory.h"
#include "ChessSquareButton.h"
#include "GameOverBackdrop.h"
#include "OnlineClient.h"

#include <QApplication>
#include <QSignalBlocker>
#include <QStyle>
#include <QPixmap>
#include <QTextBrowser>
#include <QDesktopServices>
#include <QUrl>
#include <QStackedWidget>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QProcess>
#include <QFrame>
#include <QFutureWatcher>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QTextEdit>
#include <QTextStream>
#include <QTimer>
#include <QSettings>
#include <QJsonObject>
#include <QVBoxLayout>
#include <QWidget>
#include <QtConcurrent/QtConcurrent>

#include <algorithm>
#include <array>
#include <string>

namespace {
QString q(const std::string& text) {return QString::fromStdString(text);}
QString prettyTime(int seconds) {
    return QString("%1:%2").arg(std::max(0,seconds)/60,2,10,QChar('0'))
                            .arg(std::max(0,seconds)%60,2,10,QChar('0'));
}
bool finished(GameStatus s) {return s != GameStatus::Playing && s != GameStatus::Check;}
QString gameStatusText(const Game& g) {
    switch (g.getGameStatus()) {
    case GameStatus::Playing: return g.getCurrentTurn()==Color::White?"White to move":"Black to move";
    case GameStatus::Check: return "CHECK!";
    case GameStatus::Checkmate: return g.getCurrentTurn()==Color::White?"Checkmate - Black wins":"Checkmate - White wins";
    case GameStatus::Stalemate: return "Draw - stalemate";
    case GameStatus::DrawInsufficientMaterial: return "Draw - insufficient material";
    case GameStatus::Draw75Moves: return "Draw - 75-move rule";
    case GameStatus::DrawFivefold: return "Draw - fivefold repetition";
    case GameStatus::DrawClaimed: return "Draw claimed";
    }
    return "";
}
}

// Ays dasy Qt-i gorcoxutyunnery kapum e C++-i xaghayin logikayin.
class ChessWindow : public QMainWindow {
public:
    ChessWindow() {
        setWindowTitle("CHESS | Play · Learn · Explore");
        setMinimumSize(1110, 740);
        resize(1320, 850);
        pages_=new QStackedWidget(this);
        pages_->setObjectName("pages");
        setCentralWidget(pages_);
        buildIntroPage();
        buildLegendsPage();
        buildWelcomePage();
        buildMenuPage();

        auto* main = new QWidget;
        main->setObjectName("gamePage");
        auto* screen = new QVBoxLayout(main);
        screen->setContentsMargins(30,20,30,24);
        screen->setSpacing(20);
        auto* top = new QHBoxLayout;
        auto* logo = new QLabel("♞   CHESS");
        logo->setObjectName("brand");
        top->addWidget(logo);
        top->addStretch();
        playerPill_=new QLabel("Player");
        playerPill_->setObjectName("playerPill");
        top->addWidget(playerPill_);
        auto* libraryButton=smallButton("♜   History & legends");
        top->addWidget(libraryButton);
        connect(libraryButton,&QPushButton::clicked,this,[this]{
            ++generation_;aiBusy_=false;pages_->setCurrentIndex(LibraryPage);
        });
        auto* menuButton=smallButton("←  Main menu");
        top->addWidget(menuButton);
        connect(menuButton,&QPushButton::clicked,this,[this]{
            ++generation_; aiBusy_=false;
            if(isOnline())leaveOnline();
            pages_->setCurrentIndex(MenuPage);
        });
        screen->addLayout(top);

        auto* columns = new QHBoxLayout;
        columns->setSpacing(28);
        auto* boardColumn = new QVBoxLayout;
        boardColumn->setSpacing(12);
        auto* opponentRow=new QHBoxLayout;
        topAvatar_=new QLabel;
        topAvatar_->setObjectName("opponentAvatar");
        topAvatar_->setFixedSize(86,86);
        topAvatar_->setScaledContents(true);
        opponentRow->addWidget(topAvatar_);
        topPlayerLabel_=new QLabel("AI OPPONENT");
        topPlayerLabel_->setObjectName("opponentName");
        opponentRow->addWidget(topPlayerLabel_);
        opponentRow->addStretch();
        blackClock_ = new QLabel;
        blackClock_->setObjectName("clockPill");
        opponentRow->addWidget(blackClock_);
        boardColumn->addLayout(opponentRow);

        auto* boardShell = new QFrame;
        boardShell->setObjectName("boardShell");
        auto* boardShellLayout = new QVBoxLayout(boardShell);
        boardShellLayout->setContentsMargins(7,7,7,7);
        auto* boardBox = new QWidget;
        boardBox->setObjectName("boardBox");
        auto* boardGrid = new QGridLayout(boardBox);
        boardGrid->setSpacing(0);
        boardGrid->setContentsMargins(0,0,0,0);
        for(int r=0;r<8;++r) for(int c=0;c<8;++c) {
            auto* b = new ChessSquareButton;
            cells_[r][c] = b;
            boardGrid->addWidget(b,r,c);
            connect(b,&QPushButton::clicked,this,[this,r,c]{squareClicked(r,c);});
        }
        boardShellLayout->addWidget(boardBox);
        boardColumn->addWidget(boardShell,0,Qt::AlignCenter);
        auto* meRow=new QHBoxLayout;
        bottomPlayerLabel_=new QLabel("♔   YOU");
        bottomPlayerLabel_->setObjectName("eyebrow");
        meRow->addWidget(bottomPlayerLabel_);
        meRow->addStretch();
        whiteClock_=new QLabel;
        whiteClock_->setObjectName("clockPill");
        meRow->addWidget(whiteClock_);
        boardColumn->addLayout(meRow);
        boardColumn->addStretch();
        columns->addLayout(boardColumn,0);

        auto* panelScroll = new QScrollArea;
        panelScroll->setWidgetResizable(true);
        panelScroll->setFrameShape(QFrame::NoFrame);
        panelScroll->setObjectName("panelScroll");
        panelScroll->setMinimumWidth(375);
        panelScroll->setMaximumWidth(520);
        auto* panel = new QWidget;
        panel->setObjectName("sidebarPanel");
        auto* sidebar = new QVBoxLayout(panel);
        sidebar->setContentsMargins(4,0,10,5);
        sidebar->setSpacing(13);

        auto* heading = new QLabel("GAME OVERVIEW");
        heading->setObjectName("panelHeading");
        sidebar->addWidget(heading);
        status_ = new QLabel;
        status_->setObjectName("statusText");
        status_->setWordWrap(true);
        sidebar->addWidget(status_);
        note_ = new QLabel("Select a piece, then a highlighted square.");
        note_->setObjectName("helperText");
        note_->setWordWrap(true);
        note_->setMinimumHeight(42);
        sidebar->addWidget(note_);

        rivalCard_=new QFrame;
        rivalCard_->setObjectName("rivalCard");
        auto* rivalRow=new QHBoxLayout(rivalCard_);
        rivalRow->setContentsMargins(13,12,13,12);
        rivalRow->setSpacing(14);
        rivalPreview_=new QLabel;
        rivalPreview_->setObjectName("opponentAvatar");
        rivalPreview_->setFixedSize(108,108);
        rivalPreview_->setScaledContents(true);
        rivalRow->addWidget(rivalPreview_);
        auto* rivalInfo=new QVBoxLayout;
        rivalName_=new QLabel("ARAM · AI RIVAL");
        rivalName_->setObjectName("opponentName");
        rivalName_->setWordWrap(true);
        rivalInfo->addWidget(rivalName_);
        auto* smallNote=new QLabel("Your rival is a chess algorithm, not an online human player.");
        smallNote->setObjectName("subtleText");smallNote->setWordWrap(true);
        rivalInfo->addWidget(smallNote);
        rivalInfo->addStretch();
        rivalRow->addLayout(rivalInfo,1);
        sidebar->addWidget(rivalCard_);

        auto* settingsFrame = new QFrame;
        settingsFrame->setObjectName("settingsCard");
        auto* settings = new QVBoxLayout(settingsFrame);
        settings->setContentsMargins(18,15,18,16);
        settings->setSpacing(10);
        auto* settingsHeading=new QLabel("GAME SETTINGS");
        settingsHeading->setObjectName("sectionTitle");
        settings->addWidget(settingsHeading);
        auto* choose = new QGridLayout;
        choose->setHorizontalSpacing(12);
        choose->setVerticalSpacing(9);
        choose->setColumnStretch(1,1);
        choose->addWidget(new QLabel("Mode"),0,0);
        mode_ = new QComboBox;
        mode_->addItems({"Player vs AI","Player vs Player","Self Study","AI vs AI","Chess Puzzles","Learn Chess · AI Tutor","Online Multiplayer"});
        choose->addWidget(mode_,0,1);
        choose->addWidget(new QLabel("Your color"),1,0);
        side_ = new QComboBox;side_->addItems({"White","Black"});
        choose->addWidget(side_,1,1);
        choose->addWidget(new QLabel("White AI"),2,0);
        whiteLevel_ = new QComboBox;whiteLevel_->addItems({"Easy (1)","Medium (2)","Hard (3)","Expert (4)"});whiteLevel_->setCurrentIndex(1);
        choose->addWidget(whiteLevel_,2,1);
        choose->addWidget(new QLabel("Black AI"),3,0);
        blackLevel_ = new QComboBox;blackLevel_->addItems({"Easy (1)","Medium (2)","Hard (3)","Expert (4)"});blackLevel_->setCurrentIndex(1);
        choose->addWidget(blackLevel_,3,1);
        choose->addWidget(new QLabel("Clock"),4,0);
        clockChoice_ = new QComboBox;clockChoice_->addItems({"No clock","3 minutes","5 minutes","10 minutes"});
        choose->addWidget(clockChoice_,4,1);
        choose->addWidget(new QLabel("Board theme"),5,0);
        theme_ = new QComboBox;theme_->addItems({"Classic","Ocean","Forest","Slate"});
        choose->addWidget(theme_,5,1);
        choose->addWidget(new QLabel("AI opponent"),6,0);
        avatarChoice_=new QComboBox;
        avatarChoice_->addItems({"Aram · Strategic", "Ani · Friendly"});
        choose->addWidget(avatarChoice_,6,1);
        settings->addLayout(choose);
        sidebar->addWidget(settingsFrame);

        onlineCard_=new QFrame;
        onlineCard_->setObjectName("settingsCard");
        auto* onlineLayout=new QVBoxLayout(onlineCard_);
        onlineLayout->setContentsMargins(18,14,18,14);
        auto* onlineHead=new QLabel("ONLINE MATCH");
        onlineHead->setObjectName("sectionTitle");
        onlineLayout->addWidget(onlineHead);
        onlineMatchInfo_=new QLabel("Waiting for another player...");
        onlineMatchInfo_->setObjectName("helperText");
        onlineMatchInfo_->setWordWrap(true);
        onlineLayout->addWidget(onlineMatchInfo_);
        auto* actions1=new QHBoxLayout;
        auto* offerDraw=smallButton("Offer draw");
        auto* acceptDraw=smallButton("Accept draw");
        auto* declineDraw=smallButton("Decline");
        actions1->addWidget(offerDraw);actions1->addWidget(acceptDraw);actions1->addWidget(declineDraw);
        onlineLayout->addLayout(actions1);
        auto* actions2=new QHBoxLayout;
        auto* resign=smallButton("Resign");
        auto* rematch=smallButton("Rematch");
        auto* leave=smallButton("Leave room");
        actions2->addWidget(resign);actions2->addWidget(rematch);actions2->addWidget(leave);
        onlineLayout->addLayout(actions2);
        sidebar->addWidget(onlineCard_);
        connect(offerDraw,&QPushButton::clicked,this,[this]{onlineClient_->send({{"type","offer_draw"}});});
        connect(acceptDraw,&QPushButton::clicked,this,[this]{onlineClient_->send({{"type","accept_draw"}});});
        connect(declineDraw,&QPushButton::clicked,this,[this]{onlineClient_->send({{"type","decline_draw"}});});
        connect(resign,&QPushButton::clicked,this,[this]{
            if(QMessageBox::question(this,"Resign game","Are you sure you want to resign?")==QMessageBox::Yes)
                onlineClient_->send({{"type","resign"}});
        });
        connect(rematch,&QPushButton::clicked,this,[this]{onlineClient_->send({{"type","rematch"}});note_->setText("Rematch requested. Waiting for opponent.");});
        connect(leave,&QPushButton::clicked,this,[this]{leaveOnline();pages_->setCurrentIndex(MenuPage);});

        tutorCard_=new QFrame;
        tutorCard_->setObjectName("tutorCard");
        auto* tutorLayout=new QVBoxLayout(tutorCard_);
        tutorLayout->setContentsMargins(16,16,16,16);
        tutorLayout->setSpacing(10);
        auto* tutorHeading=new QLabel("YOUR CHESS TUTOR");
        tutorHeading->setObjectName("sectionTitle");
        tutorLayout->addWidget(tutorHeading);
        auto* tutorInfo=new QLabel("Learn the rules, explore the position, and ask the built-in tutor for guidance.");
        tutorInfo->setObjectName("helperText");tutorInfo->setWordWrap(true);
        tutorLayout->addWidget(tutorInfo);
        lessonChoice_=new QComboBox;
        for(const auto& lesson:ChessEducation::lessons())lessonChoice_->addItem(q(lesson.title));
        tutorLayout->addWidget(lessonChoice_);
        auto* lessonButtons=new QHBoxLayout;
        auto* showLesson=smallButton("OPEN LESSON");
        auto* suggest=smallButton("SUGGEST MOVE");
        lessonButtons->addWidget(showLesson);lessonButtons->addWidget(suggest);
        tutorLayout->addLayout(lessonButtons);
        tutorText_=new QTextEdit;
        tutorText_->setObjectName("tutorText");
        tutorText_->setReadOnly(true);
        tutorText_->setMinimumHeight(150);
        tutorLayout->addWidget(tutorText_);
        tutorQuestion_=new QLineEdit;
        tutorQuestion_->setPlaceholderText("Ask e.g. How does the knight move?");
        tutorLayout->addWidget(tutorQuestion_);
        auto* ask=smallButton("ASK THE TUTOR  →");
        tutorLayout->addWidget(ask);
        auto* explainPos=smallButton("EXPLAIN POSITION");
        tutorLayout->addWidget(explainPos);
        sidebar->addWidget(tutorCard_);
        connect(showLesson,&QPushButton::clicked,this,[this]{showCurrentLesson();});
        connect(lessonChoice_,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int){showCurrentLesson();});
        connect(suggest,&QPushButton::clicked,this,[this]{showAnalysis(false);});
        connect(explainPos,&QPushButton::clicked,this,[this]{tutorText_->setPlainText(q(ChessEducation::explainPosition(game_.getState())));});
        connect(ask,&QPushButton::clicked,this,[this]{answerTutorQuestion();});
        connect(tutorQuestion_,&QLineEdit::returnPressed,this,[this]{answerTutorQuestion();});

        auto* modes = new QHBoxLayout;
        auto* newButton = primaryButton("+  New game");
        auto* flipButton = smallButton("⇄  Flip board");
        modes->addWidget(newButton,2);modes->addWidget(flipButton,1);
        sidebar->addLayout(modes);

        auto* edit = new QHBoxLayout;
        auto* undo = smallButton("↶  Undo");
        auto* redo = smallButton("↷  Redo");
        auto* replayBack = smallButton("◀  Replay");
        auto* replayNext = smallButton("Replay  ▶");
        edit->addWidget(undo);edit->addWidget(redo);edit->addWidget(replayBack);edit->addWidget(replayNext);
        sidebar->addLayout(edit);
        playFromHereButton_=smallButton("PLAY FROM THIS POSITION");
        sidebar->addWidget(playFromHereButton_);
        connect(playFromHereButton_,&QPushButton::clicked,this,[this]{continueFromReplay();});

        auto* tools = new QHBoxLayout;
        auto* hint = smallButton("✦  Hint");
        auto* analysis = smallButton("⌕  Analyze");
        auto* nextPuzzle = smallButton("Next puzzle");
        tools->addWidget(hint);tools->addWidget(analysis);tools->addWidget(nextPuzzle);
        sidebar->addLayout(tools);
        coach_ = new QCheckBox("Coach mode  ·  Explain my moves");
        sidebar->addWidget(coach_);

        auto* evalHeading = new QLabel("POSITION EVALUATION");
        evalHeading->setObjectName("sectionTitle");
        sidebar->addWidget(evalHeading);
        evalBar_ = new QProgressBar;
        evalBar_->setRange(0,100);
        evalBar_->setValue(50);
        evalBar_->setFormat("Position evaluation: 0.00");
        evalBar_->setMinimumHeight(24);
        sidebar->addWidget(evalBar_);
        auto* historyHeading = new QLabel("MOVE HISTORY");
        historyHeading->setObjectName("sectionTitle");
        sidebar->addWidget(historyHeading);
        historyText_ = new QTextEdit;
        historyText_->setReadOnly(true);
        historyText_->setMinimumHeight(82);
        historyText_->setMaximumHeight(115);
        sidebar->addWidget(historyText_);

        auto* fenHeading=new QLabel("POSITION / FILES");
        fenHeading->setObjectName("sectionTitle");
        sidebar->addWidget(fenHeading);
        fen_ = new QLineEdit;
        fen_->setPlaceholderText("Paste a FEN position...");
        sidebar->addWidget(fen_);
        auto* io1 = new QHBoxLayout;
        auto* copyFen = smallButton("Copy FEN");
        auto* loadFen = smallButton("Load FEN");
        auto* saveFen = smallButton("Save FEN");
        auto* openFen = smallButton("Open FEN");
        auto* savePgn = smallButton("Save PGN");
        auto* loadPgn = smallButton("Open PGN");
        io1->addWidget(copyFen);io1->addWidget(loadFen);
        sidebar->addLayout(io1);
        auto* io2 = new QHBoxLayout;
        io2->addWidget(saveFen);io2->addWidget(openFen);
        sidebar->addLayout(io2);
        auto* io3 = new QHBoxLayout;
        io3->addWidget(savePgn);io3->addWidget(loadPgn);
        sidebar->addLayout(io3);
        auto* drawButton = smallButton("Claim draw when available");
        sidebar->addWidget(drawButton);
        sidebar->addStretch();
        panelScroll->setWidget(panel);
        columns->addWidget(panelScroll,1);
        screen->addLayout(columns,1);
        pages_->addWidget(main);
        buildLibraryPage();
        buildOnlinePage(); // Ejeri hertakanutyuny: neratsutyun, legendner, profil, menyu, xagh, gradaran, online spasasrah.
        buildResultPage(); // Xaghi avartin ardyunqi ejy amboghjov poxarinum e taxtaki ejin.
        connect(pages_,&QStackedWidget::currentChanged,this,[this](int index) {
            // Ejic durs galis konfeti patkerumy dadarecnum enq.
            if(index!=ResultPage && resultBackdrop_)
                resultBackdrop_->setCelebration(false);
        });

        connect(newButton,&QPushButton::clicked,this,[this]{
            if(isOnline()){
                onlineClient_->send({{"type","rematch"}});
                note_->setText("Rematch requested. Both players must agree.");
            } else newGame();
        });
        connect(flipButton,&QPushButton::clicked,this,[this]{flipped_=!flipped_;refresh();});
        connect(mode_,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int index){
            if(index==OnlineMode){pages_->setCurrentIndex(OnlinePage);return;}
            if(onlineClient_ && onlineClient_->isConnected())leaveOnline();
            newGame();
        });
        connect(side_,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int){if(!isOnline())newGame();});
        connect(clockChoice_,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int){if(!isOnline())newGame();});
        connect(theme_,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int){refresh();});
        connect(avatarChoice_,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int){refreshClocks();});
        connect(undo,&QPushButton::clicked,this,[this]{
            if(isOnline())return;
            ++generation_; aiBusy_=false;viewIndex_=-1; selected_={-1,-1};hintFrom_={-1,-1};
            if(game_.undoMove()) {puzzleSolved_=false;note_->setText("Move undone.");}
            refresh();scheduleAi();
        });
        connect(redo,&QPushButton::clicked,this,[this]{
            if(isOnline())return;
            ++generation_; aiBusy_=false;viewIndex_=-1; selected_={-1,-1};hintFrom_={-1,-1};
            if(game_.redoMove()){note_->setText("Move restored.");resultDismissed_=false;}
            refresh();scheduleAi();
        });
        connect(replayBack,&QPushButton::clicked,this,[this]{
            if(isOnline())return;
            const int max = static_cast<int>(game_.getMoveHistory().size());
            if(viewIndex_<0)viewIndex_=max;
            if(viewIndex_>0)--viewIndex_;
            refresh();
        });
        connect(replayNext,&QPushButton::clicked,this,[this]{
            if(isOnline())return;
            if(viewIndex_>=0) {
                if(++viewIndex_ >= static_cast<int>(game_.getMoveHistory().size()))viewIndex_=-1;
                refresh();scheduleAi();
            }
        });
        connect(hint,&QPushButton::clicked,this,[this]{if(!isOnline())showAnalysis(false);});
        connect(analysis,&QPushButton::clicked,this,[this]{if(!isOnline())showAnalysis(true);});
        connect(nextPuzzle,&QPushButton::clicked,this,[this]{
            puzzleId_=(puzzleId_+1)%static_cast<int>(Puzzles::all().size());
            if(mode_->currentIndex()!=PuzzleMode)mode_->setCurrentIndex(PuzzleMode);
            else newGame();
        });
        connect(copyFen,&QPushButton::clicked,this,[this]{
            QApplication::clipboard()->setText(q(ChessNotation::toFen(game_.getState())));
            note_->setText("FEN copied.");
        });
        connect(loadFen,&QPushButton::clicked,this,[this]{if(!isOnline())importFen();});
        connect(saveFen,&QPushButton::clicked,this,[this]{
            const QString filename=QFileDialog::getSaveFileName(this,"Save position","chess_position.fen","FEN Files (*.fen *.txt)");
            if(filename.isEmpty())return;
            QFile file(filename);
            if(!file.open(QIODevice::WriteOnly|QIODevice::Text)){QMessageBox::warning(this,"Save FEN","Cannot write file.");return;}
            QTextStream output(&file);output<<q(ChessNotation::toFen(game_.getState()))<<'\n';
            note_->setText("FEN saved: "+filename);
        });
        connect(openFen,&QPushButton::clicked,this,[this]{
            if(isOnline())return;
            const QString filename=QFileDialog::getOpenFileName(this,"Open position",QString(),"FEN Files (*.fen *.txt)");
            if(filename.isEmpty())return;
            QFile file(filename);
            if(!file.open(QIODevice::ReadOnly|QIODevice::Text)){QMessageBox::warning(this,"Open FEN","Cannot read file.");return;}
            fen_->setText(QTextStream(&file).readLine());
            importFen();
        });
        connect(savePgn,&QPushButton::clicked,this,[this]{savePgnFile();});
        connect(loadPgn,&QPushButton::clicked,this,[this]{if(!isOnline())openPgnFile();});
        connect(drawButton,&QPushButton::clicked,this,[this]{
            if(isOnline()){onlineClient_->send({{"type","claim_draw"}});return;}
            if(game_.claimDraw()) {note_->setText("Draw claimed.");++generation_;refresh();}
            else QMessageBox::information(this,"Draw","No draw claim is available in this position.");
        });
        ticker_ = new QTimer(this);
        connect(ticker_,&QTimer::timeout,this,[this]{
            if(isOnline() || !clockStarted_ || timeLimit_==0 || gameOver() || viewIndex_>=0 || pages_->currentIndex()!=GamePage)return;
            int& seconds=game_.getCurrentTurn()==Color::White?whiteTime_:blackTime_;
            if(--seconds<=0) {
                seconds=0;timeout_=true;++generation_;
                note_->setText(game_.getCurrentTurn()==Color::White?"White lost on time.":"Black lost on time.");
            }
            refreshClocks();refreshStatus();
            showResultIfNeeded();
        });
        ticker_->start(1000);
        newGame();
        pages_->setCurrentIndex(IntroPage); // Skzum cucadrum enq voghjuyni ejy.
    }

private:
    static constexpr int IntroPage = 0;
    static constexpr int LegendsPage = 1;
    static constexpr int ProfilePage = 2;
    static constexpr int MenuPage = 3;
    static constexpr int GamePage = 4;
    static constexpr int LibraryPage = 5;
    static constexpr int OnlinePage = 6;
    static constexpr int ResultPage = 7;

    // Ays indexnery petq e hamynknen Mode yntracanki tarreri het.
    static constexpr int PlayVsAi = 0;
    static constexpr int TwoPlayers = 1;
    static constexpr int SelfStudy = 2;
    static constexpr int AiVsAi = 3;
    static constexpr int PuzzleMode = 4;
    static constexpr int TutorMode = 5;
    static constexpr int OnlineMode = 6;

    static QPushButton* primaryButton(const QString& label) {
        auto* button = new QPushButton(label);
        button->setProperty("primary", true);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(42);
        return button;
    }
    static QPushButton* smallButton(const QString& label) {
        auto* button = new QPushButton(label);
        button->setCursor(Qt::PointingHandCursor);
        button->setMinimumHeight(38);
        return button;
    }
    // Hamarrrot voghjuyni ej` khosqov ev mejberumnerov.
    void buildIntroPage() {
        auto* page = new QWidget;
        page->setObjectName("introPage");
        auto* root = new QVBoxLayout(page);
        root->setContentsMargins(64, 40, 64, 40);
        root->setSpacing(20);

        auto* brand = new QLabel("CHESS");
        brand->setObjectName("brand");
        root->addWidget(brand);
        root->addStretch(2);

        auto* hero = new QHBoxLayout;
        hero->setSpacing(42);
        auto* left = new QVBoxLayout;
        left->setSpacing(19);
        left->addStretch();
        auto* kicker = new QLabel("WELCOME TO CHESS");
        kicker->setObjectName("eyebrow");
        left->addWidget(kicker);
        auto* heading = new QLabel("IT IS\nYOUR TURN");
        heading->setObjectName("introTitle");
        left->addWidget(heading);
        auto* message = new QLabel("A world of strategy, great players, and new possibilities.\n"
                                   "Play. Learn. Explore.");
        message->setObjectName("heroDescription");
        message->setWordWrap(true);
        left->addWidget(message);
        left->addSpacing(22);
        auto* next = primaryButton("NEXT  →");
        next->setMinimumWidth(205);
        next->setMaximumWidth(265);
        next->setMinimumHeight(56);
        left->addWidget(next);
        left->addStretch();
        hero->addLayout(left, 3);

        auto* quotes = new QFrame;
        quotes->setObjectName("quoteCard");
        quotes->setMinimumWidth(330);
        quotes->setMaximumWidth(450);
        auto* quoteLayout = new QVBoxLayout(quotes);
        quoteLayout->setContentsMargins(30, 30, 30, 32);
        quoteLayout->setSpacing(13);
        auto* qLabel = new QLabel("WORDS TO PLAY BY");
        qLabel->setObjectName("eyebrow");
        quoteLayout->addWidget(qLabel);
        auto addQuote = [quoteLayout](const QString& text, const QString& author) {
            auto* quote = new QLabel("\"" + text + "\"");
            quote->setWordWrap(true);
            quote->setObjectName("quoteText");
            quoteLayout->addWidget(quote);
            auto* by = new QLabel("— " + author);
            by->setObjectName("quoteAuthor");
            quoteLayout->addWidget(by);
            quoteLayout->addSpacing(15);
        };
        addQuote("In life, as in chess, forethought wins.", "Charles Buxton");
        addQuote("Even a poor plan is better than no plan at all.", "Mikhail Chigorin");
        addQuote("One bad move nullifies forty good ones.", "Horowitz");
        quoteLayout->addStretch();
        hero->addWidget(quotes, 2);
        root->addLayout(hero, 6);
        root->addStretch();
        auto* footer = new QLabel("01 / 03    WELCOME                          STRATEGY  ·  CURIOSITY  ·  COURAGE");
        footer->setObjectName("subtleText");
        root->addWidget(footer);
        pages_->addWidget(page);
        connect(next, &QPushButton::clicked, this, [this]{
            legendSlides_->setCurrentIndex(0);
            pages_->setCurrentIndex(LegendsPage);
        });
    }

    // Yuraqanchyur shakhmatisti hamar arandzin ej. Dzaxic` chapery pahpanogh mec patker,
    // ajic` hesht kardacvogh patmutyun. Dimankarnery chen dzgvel kam ktrvel.
    void buildLegendsPage() {
        auto* page=new QWidget;
        page->setObjectName("legendsPage");
        auto* outer=new QVBoxLayout(page);
        outer->setContentsMargins(54,28,54,30);
        outer->setSpacing(22);
        auto* header=new QHBoxLayout;
        auto* logo=new QLabel("CHESS");
        logo->setObjectName("brand");
        header->addWidget(logo);
        header->addStretch();
        legendCounter_=new QLabel("01 / 04  ·  CHESS LEGENDS");
        legendCounter_->setObjectName("eyebrow");
        header->addWidget(legendCounter_);
        outer->addLayout(header);
        legendSlides_=new QStackedWidget;
        legendSlides_->setObjectName("legendSlides");
        outer->addWidget(legendSlides_,1);

        struct Legend {
            const char* name;
            const char* subtitle;
            const char* years;
            const char* bio;
            const char* image;
            const char* reference;
        };
        const Legend people[] = {
            {"LEVON ARONIAN", "CREATIVITY · ARMENIA", "BORN 1982 · YEREVAN",
             "Levon Aronian grew up in Yerevan and became one of the world's most imaginative grandmasters. "
             "His games combine original ideas, energetic piece play, and a willingness to seek opportunities where others see only complications.\n\n"
             "Aronian won the FIDE World Cup twice, in 2005 and 2017. He also played a major role in Armenia's "
             "Chess Olympiad gold medals in 2006, 2008, and 2012, victories celebrated throughout the country. "
             "Since 2021, he has represented the United States in international competition.\n\n"
             "WHAT TO LEARN FROM HIM\nCreative thinking, active pieces, and confidence in unusual positions.",
             ":/legends/aronian.jpg","https://commons.wikimedia.org/wiki/Category:Levon_Aronian"},
            {"TIGRAN PETROSIAN", "THE IRON TIGRAN · ARMENIA", "1929–1984 · WORLD CHAMPION",
             "Tigran Petrosian was the ninth World Chess Champion, holding the title from 1963 to 1969. "
             "He became famous for an extraordinary defensive instinct and a deep understanding of positional chess.\n\n"
             "Rather than waiting to be attacked, Petrosian often recognized an opponent's plans long before "
             "they became dangerous. This style is called prophylaxis: preventing threats before they appear. "
             "His victories showed that patience and careful planning can be as powerful as a direct attack.\n\n"
             "WHAT TO LEARN FROM HIM\nProtect your king, anticipate threats, and improve your position step by step.",
             ":/legends/petrosian.jpg","https://museum.fide.com/champions/tigran-petrosian"},
            {"GARRY KASPAROV", "INTENSITY · INNOVATION", "BORN 1963 · WORLD CHAMPION",
             "Garry Kasparov became the youngest undisputed World Chess Champion in 1985, at the age of 22. "
             "He remained classical world champion until 2000 and is renowned for dynamic attacks and outstanding opening preparation.\n\n"
             "Kasparov pushed the study of chess forward through intensive analysis and early use of computers "
             "in preparation. His 1997 match against IBM's Deep Blue became a milestone in the history of artificial intelligence.\n\n"
             "WHAT TO LEARN FROM HIM\nDevelop with purpose, calculate forcing moves, and prepare for your opponent's ideas.",
             ":/legends/kasparov.jpg","https://museum.fide.com/champions/garry-kasparov"},
            {"MAGNUS CARLSEN", "PRECISION · ENDGAME MASTERY", "BORN 1990 · NORWAY",
             "Magnus Carlsen won the World Chess Championship in 2013 and defended the classical title through 2023. "
             "His exceptional strength lies in turning small, almost invisible advantages into wins.\n\n"
             "Carlsen is known for deep strategic understanding, relentless concentration, and superb technique "
             "in endgames. He has inspired a new generation to value every phase of a game—not only spectacular attacks.\n\n"
             "WHAT TO LEARN FROM HIM\nStay patient, improve your pieces, and never underestimate a small advantage.",
             ":/legends/carlsen.jpg","https://museum.fide.com/champions/magnus-carlsen"}
        };
        for(int i=0;i<4;++i) {
            const Legend& person=people[i];
            auto* slide=new QWidget;
            auto* split=new QHBoxLayout(slide);
            split->setContentsMargins(0,6,0,8);
            split->setSpacing(44);
            auto* artwork=new QFrame;
            artwork->setObjectName("legendArtFrame");
            artwork->setMinimumWidth(485);
            artwork->setMaximumWidth(525);
            auto* artLayout=new QVBoxLayout(artwork);
            artLayout->setContentsMargins(18,18,18,18);
            auto* portrait=new QLabel;
            portrait->setObjectName("legendPortraitLarge");
            portrait->setAlignment(Qt::AlignCenter);
            portrait->setMinimumSize(440,440);
            portrait->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
            const QPixmap image(person.image);
            // KeepAspectRatio-y pahpanum e patkeri hamamasnutyunnery. Aystex setScaledContents(true) chenq ogtagorcum.
            portrait->setPixmap(image.scaled(440,480,Qt::KeepAspectRatio,Qt::SmoothTransformation));
            artLayout->addWidget(portrait,1);
            auto* artworkCaption=new QLabel("ARTISTIC PORTRAIT · NOT AN ARCHIVAL PHOTO");
            artworkCaption->setObjectName("eyebrow");
            artworkCaption->setAlignment(Qt::AlignCenter);
            artLayout->addWidget(artworkCaption);
            split->addWidget(artwork,5);

            auto* story=new QVBoxLayout;
            story->setSpacing(15);
            story->addStretch();
            auto* subtitle=new QLabel(person.subtitle);
            subtitle->setObjectName("eyebrow");
            story->addWidget(subtitle);
            auto* title=new QLabel(person.name);
            title->setObjectName("legendHeroName");
            title->setWordWrap(true);
            story->addWidget(title);
            auto* year=new QLabel(person.years);
            year->setObjectName("legendBadge");
            story->addWidget(year);
            auto* detail=new QLabel(QString::fromUtf8(person.bio));
            detail->setObjectName("legendStory");
            detail->setWordWrap(true);
            detail->setAlignment(Qt::AlignTop|Qt::AlignLeft);
            story->addWidget(detail,1);
            auto* real=smallButton("VIEW AUTHENTIC PHOTOS  ↗");
            real->setMaximumWidth(250);
            story->addWidget(real);
            const QUrl reference(person.reference);
            connect(real,&QPushButton::clicked,this,[reference]{
                QDesktopServices::openUrl(reference);
            });
            story->addStretch();
            split->addLayout(story,6);
            legendSlides_->addWidget(slide);
        }
        auto* footer=new QHBoxLayout;
        auto* back=smallButton("←  PREVIOUS");
        back->setMinimumWidth(165);
        footer->addWidget(back);
        footer->addStretch();
        auto* next=primaryButton("NEXT LEGEND  →");
        next->setMinimumWidth(230);
        next->setMinimumHeight(50);
        footer->addWidget(next);
        outer->addLayout(footer);
        pages_->addWidget(page);
        auto update=[this,next]{
            const int index=legendSlides_->currentIndex();
            legendCounter_->setText(QString("%1 / 04  ·  CHESS LEGENDS").arg(index+1,2,10,QChar('0')));
            next->setText(index==3?"NEXT  ·  CREATE PROFILE  →":"NEXT LEGEND  →");
        };
        connect(back,&QPushButton::clicked,this,[this,update]{
            if(legendSlides_->currentIndex()==0)pages_->setCurrentIndex(IntroPage);
            else legendSlides_->setCurrentIndex(legendSlides_->currentIndex()-1);
            update();
        });
        connect(next,&QPushButton::clicked,this,[this,update]{
            if(legendSlides_->currentIndex()==3){pages_->setCurrentIndex(ProfilePage);firstNameField_->setFocus();}
            else legendSlides_->setCurrentIndex(legendSlides_->currentIndex()+1);
            update();
        });
        connect(legendSlides_,&QStackedWidget::currentChanged,this,[update](int){update();});
    }

    void buildWelcomePage() {
        auto* page=new QWidget;
        page->setObjectName("welcomePage");
        auto* outer=new QVBoxLayout(page);
        outer->setContentsMargins(48,25,48,25);
        auto* profileHeader = new QHBoxLayout;
        auto* header=new QLabel("♞   CHESS");
        header->setObjectName("brand");
        profileHeader->addWidget(header);
        profileHeader->addStretch();
        auto* backToLegends=smallButton("←  BACK TO LEGENDS");
        profileHeader->addWidget(backToLegends);
        connect(backToLegends,&QPushButton::clicked,this,[this]{
            pages_->setCurrentIndex(LegendsPage);
        });
        outer->addLayout(profileHeader);
        outer->addStretch();
        auto* content=new QHBoxLayout;
        content->setSpacing(48);
        auto* story=new QVBoxLayout;
        story->addStretch();
        auto* eyebrow=new QLabel("YOUR BOARD. YOUR STORY.");
        eyebrow->setObjectName("eyebrow");
        story->addWidget(eyebrow);
        auto* headline=new QLabel("MAKE YOUR\nNEXT MOVE.");
        headline->setObjectName("heroTitle");
        story->addWidget(headline);
        auto* desc=new QLabel("Your story starts with a name.\nNext, choose how you want to play.");
        desc->setObjectName("heroDescription");
        story->addWidget(desc);
        story->addSpacing(32);
        auto* symbol=new QLabel("♚      ♞      ♕");
        symbol->setObjectName("heroPieces");
        story->addWidget(symbol);
        story->addStretch();
        content->addLayout(story,1);
        auto* form=new QFrame;
        form->setObjectName("registerCard");
        form->setMinimumWidth(360);
        form->setMaximumWidth(440);
        auto* fields=new QVBoxLayout(form);
        fields->setContentsMargins(34,36,34,36);
        fields->setSpacing(13);
        auto* welcome=new QLabel("CREATE YOUR PROFILE");
        welcome->setObjectName("panelHeading");
        fields->addWidget(welcome);
        auto* sub=new QLabel("Enter your name before choosing a game mode.");
        sub->setWordWrap(true);
        sub->setObjectName("helperText");
        fields->addWidget(sub);
        fields->addSpacing(16);
        fields->addWidget(new QLabel("FIRST NAME"));
        firstNameField_=new QLineEdit;
        firstNameField_->setPlaceholderText("Your first name");
        firstNameField_->setMinimumHeight(49);
        firstNameField_->setMaxLength(48);
        fields->addWidget(firstNameField_);
        fields->addWidget(new QLabel("LAST NAME"));
        lastNameField_=new QLineEdit;
        lastNameField_->setPlaceholderText("Your last name");
        lastNameField_->setMinimumHeight(49);
        lastNameField_->setMaxLength(48);
        fields->addWidget(lastNameField_);
        fields->addSpacing(12);
        auto* go=primaryButton("NEXT  ·  CHOOSE A MODE  →");
        go->setMinimumHeight(52);
        fields->addWidget(go);
        auto* privacy=new QLabel("Your name stays in this session. No online account or password is needed.");
        privacy->setWordWrap(true);
        privacy->setObjectName("subtleText");
        fields->addWidget(privacy);
        fields->addStretch();
        content->addWidget(form);
        outer->addLayout(content,1);
        outer->addStretch();
        auto* footer=new QLabel("03 / 03    PROFILE                                LEARN  /  PLAY  /  EXPLORE");
        footer->setObjectName("subtleText");
        outer->addWidget(footer);
        pages_->addWidget(page);
        auto submit=[this]{
            QString first=firstNameField_->text().trimmed();
            QString last=lastNameField_->text().trimmed();
            if(first.isEmpty()||last.isEmpty()) {
                QMessageBox::information(this,"Your profile","Please enter your first and last name.");
                return;
            }
            firstName_=first;lastName_=last;
            if(playerPill_)playerPill_->setText("♟  "+firstName_+" "+lastName_);
            if(greeting_)greeting_->setText("WELCOME, "+firstName_.toUpper()+".");
            pages_->setCurrentIndex(MenuPage);
        };
        connect(go,&QPushButton::clicked,this,submit);
        connect(firstNameField_,&QLineEdit::returnPressed,this,[this]{lastNameField_->setFocus();});
        connect(lastNameField_,&QLineEdit::returnPressed,this,submit);
    }
    void buildMenuPage() {
        auto* page=new QWidget;
        page->setObjectName("menuPage");
        auto* outer=new QVBoxLayout(page);
        outer->setContentsMargins(48,27,48,25);
        outer->setSpacing(22);
        auto* header=new QHBoxLayout;
        auto* brand=new QLabel("♞   CHESS");
        brand->setObjectName("brand");
        header->addWidget(brand);
        header->addStretch();
        auto* switchPlayer=smallButton("Switch player");
        header->addWidget(switchPlayer);
        outer->addLayout(header);
        connect(switchPlayer,&QPushButton::clicked,this,[this]{
            firstNameField_->clear();lastNameField_->clear();pages_->setCurrentIndex(ProfilePage);
            firstNameField_->setFocus();
        });
        greeting_=new QLabel("WELCOME.");
        greeting_->setObjectName("heroTitle");
        outer->addWidget(greeting_);
        auto* choose=new QLabel("Choose your next challenge. Every mode is ready for you.");
        choose->setObjectName("heroDescription");
        outer->addWidget(choose);
        auto* grid=new QGridLayout;
        grid->setSpacing(18);
        struct ModeInfo{const char* icon;const char* name;const char* about;int index;};
        const ModeInfo modes[]={
            {"♞","PLAY VS AI","Take on the computer. Choose your level.",PlayVsAi},
            {"♚","TWO PLAYERS","Challenge a friend on the same board.",TwoPlayers},
            {"♙","SELF STUDY","Explore moves and test strategies.",SelfStudy},
            {"♛","AI VS AI","Watch two engines compete.",AiVsAi},
            {"♜","PUZZLE ARENA","Solve tactical challenges and mates.",PuzzleMode},
            {"♙","LEARN CHESS","A friendly, offline chess tutor with ten lessons.",TutorMode},
            {"♛","CHESS HISTORY","Discover chess legends and replay historic Armenian games.",-1},
            {"♙","PLAY ONLINE","Join a friend from another computer using a room code.",OnlineMode}
        };
        for(int i=0;i<8;++i) {
            auto* card=new QFrame;
            card->setObjectName("modeCard");
            card->setMinimumHeight(155);
            auto* layout=new QVBoxLayout(card);
            layout->setContentsMargins(22,14,22,15);
            layout->setSpacing(5);
            auto* icon=new QLabel(QString::fromUtf8(modes[i].icon));
            icon->setObjectName("cardIcon");
            layout->addWidget(icon);
            auto* title=new QLabel(modes[i].name);
            title->setObjectName("cardTitle");
            layout->addWidget(title);
            auto* about=new QLabel(modes[i].about);
            about->setWordWrap(true);
            about->setObjectName("subtleText");
            layout->addWidget(about);
            auto* open=primaryButton(i==6 ? "EXPLORE   →" : i==7 ? "CONNECT   →" : "START   →");
            open->setMinimumHeight(33);
            layout->addWidget(open);
            connect(open,&QPushButton::clicked,this,[this,index=modes[i].index]{
                if(index<0){++generation_;pages_->setCurrentIndex(LibraryPage);return;}
                if(index==OnlineMode){pages_->setCurrentIndex(OnlinePage);return;}
                { const QSignalBlocker blocker(mode_); mode_->setCurrentIndex(index); }
                newGame();
                pages_->setCurrentIndex(GamePage);
                scheduleAi();
            });
            grid->addWidget(card,i/3,i%3);
        }
        grid->setColumnStretch(0,1);
        grid->setColumnStretch(1,1);
        grid->setColumnStretch(2,1);
        outer->addLayout(grid);
        outer->addStretch();
        auto* foot=new QLabel("PLAY FAIR. THINK DEEP. ENJOY EVERY MOVE.");
        foot->setObjectName("eyebrow");
        outer->addWidget(foot);
        pages_->addWidget(page);
    }

    void showCurrentLesson() {
        if(!lessonChoice_ || !tutorText_)return;
        const int i=lessonChoice_->currentIndex();
        if(i<0 || i>=static_cast<int>(ChessEducation::lessons().size()))return;
        const auto& lesson=ChessEducation::lessons()[i];
        tutorText_->setPlainText(q(lesson.title)+"\n\n"+q(lesson.introduction)+"\n\nTry this: "+q(lesson.practice));
    }
    void answerTutorQuestion() {
        const QString question = tutorQuestion_->text().trimmed();
        if(question.isEmpty()) return;
        const QString search = question.toLower();
        QString answer;
        if(search.contains("hint") || search.contains("best move") || search.contains("which move")) {
            showAnalysis(false);
            tutorQuestion_->clear();
            return;
        }
        if(search.contains("knight")) answer = q(ChessEducation::explainPiece(PieceType::Knight));
        else if(search.contains("pawn")) answer = q(ChessEducation::explainPiece(PieceType::Pawn));
        else if(search.contains("bishop")) answer = q(ChessEducation::explainPiece(PieceType::Bishop));
        else if(search.contains("rook")) answer = q(ChessEducation::explainPiece(PieceType::Rook));
        else if(search.contains("queen")) answer = q(ChessEducation::explainPiece(PieceType::Queen));
        else if(search.contains("king")) answer = q(ChessEducation::explainPiece(PieceType::King));
        else if(search.contains("checkmate") || search.contains("stalemate") || search.contains("check"))
            answer = q(ChessEducation::lessons()[5].introduction);
        else if(search.contains("castle") || search.contains("castling") || search.contains("en passant") || search.contains("promotion"))
            answer = q(ChessEducation::lessons()[6].introduction);
        else if(search.contains("position") || search.contains("evaluate"))
            answer = q(ChessEducation::explainPosition(game_.getState()));
        else if(search.contains("history"))
            answer = "Open CHESS HISTORY from the main menu to explore the timeline, Armenian players, and real games.";
        else
            answer = "I am an offline, rules-based chess tutor, not an online conversational AI. "
                     "Ask about piece movement, check, castling, en passant, positions, or the best move.";
        tutorText_->setPlainText("Your question: " + question + "\n\nTutor: " + answer);
        tutorQuestion_->clear();
    }
    static QString htmlWrap(const QString& body) {
        return "<html><body style='font-family:Segoe UI,Arial; background:#101b2d;color:#e7edf6;line-height:1.7;'>"
               "<div style='padding:15px;'><style>h1{color:#efd196;}h2{color:#e6c68b;margin-top:23px;}"
               "p,li{font-size:14px;}a{color:#75dabb;}</style>"+body+"</div></body></html>";
    }
    void updateLibraryTopic() {
        const int topic = libraryTopic_->currentIndex();
        QString content;
        if(topic == 0) content = R"HTML(
<h1>A Short History of Chess</h1>
<p>Chess emerged from earlier strategy games and evolved into a worldwide intellectual sport.</p>
<h2>6th–7th centuries · India</h2><p>Chaturanga, a distant ancestor of chess, was played in India. Its rules differed substantially from today's game.</p>
<h2>7th–10th centuries · Persia and beyond</h2><p>Shatranj became popular in Persia and the wider Islamic world. Scholars and players began compiling problems and studying positions.</p>
<h2>11th–15th centuries · Europe</h2><p>Chess spread across Europe. By the end of the 15th century, new queen and bishop moves helped establish modern chess.</p>
<h2>1851 · London</h2><p>One of the first major international tournaments helped popularize organized competitive chess.</p>
<h2>1886 · First official world champion</h2><p>Wilhelm Steinitz defeated Johannes Zukertort in a match regarded as the first official World Chess Championship.</p>
<h2>1924 · FIDE</h2><p>The International Chess Federation was founded in Paris.</p>
<h2>1948 onward · The modern championship era</h2><p>Champions such as Botvinnik, Tal, Petrosian, Fischer, Karpov, Kasparov, Anand and Carlsen shaped generations of players.</p>
<h2>1997 · Deep Blue vs Kasparov</h2><p>IBM's chess computer won a six-game match against Garry Kasparov, a landmark in computer chess.</p>
<h2>Today · Learn and compete online</h2><p>Chess engines, online games, and interactive courses make practice accessible to players around the world.</p>
<p><b>Sources:</b> <a href='https://museum.fide.com/'>FIDE Open Chess Museum</a> · <a href='https://www.fide.com/'>International Chess Federation</a></p>
)HTML";
        else if(topic == 1) content = R"HTML(
<h1>Armenia's Chess Heritage</h1>
<p>Armenia's chess culture includes a world champion, celebrated grandmasters, and team Olympiad victories.</p>
<h2>Tigran Petrosian (1929–1984)</h2><p>The ninth World Chess Champion (1963–1969) was famous for prophylaxis, positional defense, and exceptional anticipation.</p>
<h2>Levon Aronian (born 1982)</h2><p>A two-time FIDE World Cup winner (2005, 2017), Aronian was a key member of Armenia's gold-medal Olympiad teams in 2006, 2008, and 2012. He has represented the United States since 2021.</p>
<h2>Vladimir Akopian</h2><p>Grandmaster and long-time Armenian national-team member, known for strong Olympiad performances.</p>
<h2>Rafael Vaganian</h2><p>Creative attacking player and one of Armenia's most accomplished grandmasters.</p>
<h2>Gabriel Sargissian</h2><p>Grandmaster whose contributions helped Armenia achieve several major team successes.</p>
<h2>Elina Danielian</h2><p>Winner of the 2021 European Women's Individual Chess Championship.</p>
<h2>Lilit Mkrtchian</h2><p>Distinguished Armenian women's grandmaster and long-serving national-team player.</p>
<h2>Olympiad gold</h2><p>Armenia's men's team won Chess Olympiad gold medals in 2006, 2008 and 2012.</p>
<p><b>Try an actual game:</b> Select Petrosian–Spassky or Aronian–Carlsen from the archive to replay moves and explore featured positions.</p>
<p><b>Sources:</b> <a href='https://museum.fide.com/champions/tigran-petrosian'>FIDE · Petrosian</a> · <a href='https://www.chessfed.am/en/static-page/detail/1'>Armenian Chess Federation</a> · <a href='https://www.chess.com/players/levon-aronian'>Levon Aronian profile</a></p>
)HTML";
        else content = R"HTML(
<h1>World Chess Legends</h1>
<h2>Wilhelm Steinitz</h2><p>Widely recognized as the first official world champion, and a pioneer of positional chess principles.</p>
<h2>Jose Raul Capablanca</h2><p>Cuban world champion renowned for natural positional judgment and endgame mastery.</p>
<h2>Mikhail Tal</h2><p>World champion remembered for daring sacrifices and imaginative attacks.</p>
<h2>Bobby Fischer</h2><p>Won the world championship from Boris Spassky in 1972.</p>
<h2>Garry Kasparov</h2><p>Classical world champion from 1985 to 2000, celebrated for deep preparation and aggressive play.</p>
<h2>Viswanathan Anand</h2><p>Indian world champion renowned for speed, versatility, and preparation.</p>
<h2>Magnus Carlsen</h2><p>Norwegian world champion from 2013 to 2023, known for endgame precision and extraordinary consistency.</p>
<h2>Judit Polgar</h2><p>The highest-rated woman in chess history; a formidable competitor in open elite tournaments.</p>
<h2>Hou Yifan</h2><p>Multiple-time Women's World Champion and a leading figure in international chess.</p>
<p><b>Further reading:</b> <a href='https://museum.fide.com/champions'>FIDE Open Chess Museum · Champions</a></p>
)HTML";
        libraryText_->setHtml(htmlWrap(content));
    }
    void openHistoricGame(bool continuePlaying) {
        const int id=libraryGameChoice_->currentIndex();
        if(id<0||id>=static_cast<int>(ChessHistory::games().size()))return;
        const auto& entry=ChessHistory::games()[id];
        Game loaded;std::string error;
        if(!ChessNotation::fromPgn(entry.pgn,loaded,error)) {
            QMessageBox::warning(this,"Archive error",q(error));return;
        }
        const auto timeline=loaded.getTimeline();
        if(entry.featuredPly>=static_cast<int>(timeline.size()))return;
        ++generation_;aiBusy_=false;resultDismissed_=false;
        mode_->blockSignals(true);mode_->setCurrentIndex(continuePlaying?5:2);mode_->blockSignals(false);
        if(continuePlaying){
            game_=Game(timeline[entry.featuredPly]);viewIndex_=-1;
            tutorText_->setPlainText(q(entry.lesson)+"\n\nYou are continuing from a historic position. You may play any legal move.");
        } else {
            game_=std::move(loaded);viewIndex_=entry.featuredPly;
        }
        flipped_=false;puzzleSolved_=false;timeout_=false;clockStarted_=false;
        selected_={-1,-1};hintFrom_={-1,-1};hintTo_={-1,-1};
        note_->setText(q(entry.title)+" — "+q(entry.lesson));
        pages_->setCurrentIndex(GamePage);
        refresh();
    }
    void continueFromReplay() {
        if(viewIndex_<0)return;
        const auto timeline=game_.getTimeline();
        if(viewIndex_>=static_cast<int>(timeline.size()))return;
        ++generation_;aiBusy_=false;
        mode_->blockSignals(true);mode_->setCurrentIndex(SelfStudy);mode_->blockSignals(false);
        game_=Game(timeline[viewIndex_]);viewIndex_=-1;
        selected_={-1,-1};hintFrom_={-1,-1};
        clockStarted_=false;timeout_=false;puzzleSolved_=false;
        note_->setText("You can now play freely from this position.");
        refresh();
    }
    void buildLibraryPage() {
        auto* page=new QWidget;page->setObjectName("libraryPage");
        auto* outer=new QVBoxLayout(page);outer->setContentsMargins(44,25,44,30);outer->setSpacing(18);
        auto* header=new QHBoxLayout;
        auto* title=new QLabel("♞   CHESS  /  HISTORY & LEGENDS");title->setObjectName("brand");
        header->addWidget(title);header->addStretch();
        auto* home=smallButton("← MAIN MENU");header->addWidget(home);
        connect(home,&QPushButton::clicked,this,[this]{pages_->setCurrentIndex(MenuPage);});
        outer->addLayout(header);
        auto* heading=new QLabel("CHESS HISTORY & ARMENIAN LEGENDS");
        heading->setObjectName("panelHeading");outer->addWidget(heading);
        auto* content=new QHBoxLayout;content->setSpacing(22);
        auto* left=new QVBoxLayout;left->setSpacing(12);
        libraryTopic_=new QComboBox;
        libraryTopic_->addItems({"History of chess","Armenian grandmasters","World chess legends"});
        left->addWidget(libraryTopic_);
        libraryText_=new QTextBrowser;
        libraryText_->setObjectName("libraryReader");
        libraryText_->setOpenExternalLinks(true);
        libraryText_->setMinimumWidth(520);
        left->addWidget(libraryText_,1);
        content->addLayout(left,2);
        auto* right=new QFrame;right->setObjectName("settingsCard");
        right->setMinimumWidth(340);right->setMaximumWidth(430);
        auto* side=new QVBoxLayout(right);side->setContentsMargins(21,20,21,23);side->setSpacing(15);
        auto* archiveTitle=new QLabel("HISTORIC GAME ARCHIVE");
        archiveTitle->setObjectName("sectionTitle");side->addWidget(archiveTitle);
        auto* sub=new QLabel("Choose a historic game, review its moves, or continue from a featured position.");
        sub->setObjectName("helperText");sub->setWordWrap(true);side->addWidget(sub);
        libraryGameChoice_=new QComboBox;
        for(const auto& entry:ChessHistory::games()) libraryGameChoice_->addItem(q(entry.title));
        side->addWidget(libraryGameChoice_);
        auto* desc=new QLabel;desc->setWordWrap(true);desc->setMinimumHeight(130);
        desc->setObjectName("helperText");side->addWidget(desc);
        auto updateDesc=[this,desc](int i){
            if(i<0)return;
            const auto& entry=ChessHistory::games()[i];
            desc->setText(q(entry.players)+"\n"+q(entry.event)+" · "+q(entry.year)+"\n\n"+q(entry.lesson));
        };
        connect(libraryGameChoice_,QOverload<int>::of(&QComboBox::currentIndexChanged),this,updateDesc);
        updateDesc(libraryGameChoice_->currentIndex());
        auto* replay=primaryButton("REPLAY HISTORIC GAME");
        auto* tryMove=primaryButton("PLAY FEATURED POSITION");
        side->addWidget(replay);side->addWidget(tryMove);
        auto* source=smallButton("VIEW GAME SOURCE  ↗");side->addWidget(source);
        connect(replay,&QPushButton::clicked,this,[this]{openHistoricGame(false);});
        connect(tryMove,&QPushButton::clicked,this,[this]{openHistoricGame(true);});
        connect(source,&QPushButton::clicked,this,[this]{
            const int i=libraryGameChoice_->currentIndex();
            if(i>=0)QDesktopServices::openUrl(QUrl(q(ChessHistory::games()[i].sourceUrl)));
        });
        auto* hint=new QLabel("Use Replay to step through the historic game. Select Play From This Position to continue independently.");
        hint->setWordWrap(true);hint->setObjectName("subtleText");side->addWidget(hint);
        side->addStretch();content->addWidget(right,1);
        outer->addLayout(content,1);
        pages_->addWidget(page);
        connect(libraryTopic_,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int){updateLibraryTopic();});
        updateLibraryTopic();
    }

    // Online spasasrahy arandzin ej e. chess_server gorcyntacy petq e
    // arden ashxati. Aranc serveri chenq cucadrum kexc xaghayin senyak.
    void buildOnlinePage() {
        onlineClient_=new OnlineClient(this);
        onlineClient_->onMessage=[this](const QJsonObject& message){handleOnlineMessage(message);};
        auto* page=new QWidget;
        page->setObjectName("onlinePage");
        auto* outer=new QVBoxLayout(page);
        outer->setContentsMargins(62,36,62,35);
        outer->setSpacing(22);
        auto* header=new QHBoxLayout;
        auto* brand=new QLabel("♞   CHESS");brand->setObjectName("brand");
        header->addWidget(brand);
        header->addStretch();
        auto* back=smallButton("←  MAIN MENU");
        header->addWidget(back);
        connect(back,&QPushButton::clicked,this,[this]{
            if(onlineClient_->isConnected())leaveOnline();
            pages_->setCurrentIndex(MenuPage);
        });
        outer->addLayout(header);
        auto* heading=new QLabel("PLAY TOGETHER. ANYWHERE.");
        heading->setObjectName("heroTitle");outer->addWidget(heading);
        auto* subtitle=new QLabel("Private two-player rooms · Server-verified legal moves · Reconnect and rematch");
        subtitle->setObjectName("heroDescription");outer->addWidget(subtitle);
        auto* config=new QFrame;config->setObjectName("registerCard");
        auto* configLayout=new QGridLayout(config);
        configLayout->setContentsMargins(23,18,23,18);
        configLayout->setVerticalSpacing(13);
        configLayout->setHorizontalSpacing(15);
        configLayout->addWidget(new QLabel("SERVER HOST"),0,0);
        onlineHostField_=new QLineEdit("127.0.0.1");
        onlineHostField_->setPlaceholderText("e.g. 127.0.0.1 or your server IP");
        configLayout->addWidget(onlineHostField_,0,1);
        configLayout->addWidget(new QLabel("PORT"),0,2);
        onlinePortField_=new QLineEdit("45881");
        onlinePortField_->setMaximumWidth(120);
        configLayout->addWidget(onlinePortField_,0,3);
        configLayout->addWidget(new QLabel("TIME CONTROL"),1,0);
        onlineClockChoice_=new QComboBox;
        onlineClockChoice_->addItems({"No clock","3 minutes","5 minutes","10 minutes"});
        onlineClockChoice_->setCurrentIndex(2);
        configLayout->addWidget(onlineClockChoice_,1,1);
        configLayout->addWidget(new QLabel("ROOM CODE"),1,2);
        onlineCodeField_=new QLineEdit;
        onlineCodeField_->setPlaceholderText("Enter 8-character code");
        onlineCodeField_->setMaxLength(8);
        configLayout->addWidget(onlineCodeField_,1,3);
        outer->addWidget(config);
        auto* actions=new QHBoxLayout;
        actions->setSpacing(18);
        auto* create=primaryButton("+  CREATE ROOM");
        auto* join=primaryButton("JOIN WITH CODE  →");
        auto* reconnect=smallButton("RECONNECT PREVIOUS ROOM");
        for(auto* b:{create,join,reconnect}){b->setMinimumHeight(55);actions->addWidget(b);}
        outer->addLayout(actions);
        auto* startLocal=smallButton("START LOCAL SERVER  ·  SAME PC TEST");
        startLocal->setMaximumWidth(320);
        outer->addWidget(startLocal);
        connect(startLocal,&QPushButton::clicked,this,[this]{
#ifdef Q_OS_WIN
            const QString serverFile="chess_server.exe";
#else
            const QString serverFile="chess_server";
#endif
            const QString path=QCoreApplication::applicationDirPath()+"/"+serverFile;
            if(!QFileInfo::exists(path)){
                onlineLobbyInfo_->setText("Server executable not found. In Qt Creator select Build All first.");
                return;
            }
            bool ok=false;
            const uint port=onlinePortField_->text().toUInt(&ok);
            if(!ok||port==0||port>65535){
                onlineLobbyInfo_->setText("Choose a valid port number first.");return;
            }
            const bool started=QProcess::startDetached(path,{"127.0.0.1",QString::number(port)},
                                                        QCoreApplication::applicationDirPath());
            onlineLobbyInfo_->setText(started?
                "Local server launch requested. Use 127.0.0.1 and click Create Room. "
                "Keep the server process running while playing.":
                "Cannot start the server. Try running chess_server in Qt Creator.");
        });
        onlineRoomInfo_=new QLabel("Your invite code will appear here after creating a room.");
        onlineRoomInfo_->setObjectName("panelHeading");
        onlineRoomInfo_->setWordWrap(true);
        outer->addWidget(onlineRoomInfo_);
        auto* copy=smallButton("COPY INVITE CODE");
        copy->setMaximumWidth(230);
        outer->addWidget(copy);
        connect(copy,&QPushButton::clicked,this,[this]{
            if(!onlineRoom_.isEmpty())QApplication::clipboard()->setText(onlineRoom_);
        });
        onlineLobbyInfo_=new QLabel("A CHESS server must be running before creating or joining a room. "
            "For two windows on one computer, use 127.0.0.1. For different cities, use a reachable hosted server.");
        onlineLobbyInfo_->setObjectName("helperText");
        onlineLobbyInfo_->setWordWrap(true);
        outer->addWidget(onlineLobbyInfo_);
        outer->addStretch();
        auto* footer=new QLabel("PRIVATE ROOMS  ·  NO PASSWORD REQUIRED  ·  SECURE HOSTING REQUIRES TLS");
        footer->setObjectName("eyebrow");outer->addWidget(footer);
        pages_->addWidget(page);
        auto start=[this](const QJsonObject& request){
            bool ok=false;
            const uint parsed=onlinePortField_->text().toUInt(&ok);
            if(!ok||parsed==0||parsed>65535){
                onlineLobbyInfo_->setText("Enter a valid port number between 1 and 65535.");return;
            }
            const QString host=onlineHostField_->text().trimmed();
            if(host.isEmpty()){onlineLobbyInfo_->setText("Enter a server address.");return;}
            onlineLobbyInfo_->setText("Connecting to "+host+":"+QString::number(parsed)+"...");
            onlineClient_->connectAndSend(host,static_cast<quint16>(parsed),request);
        };
        connect(create,&QPushButton::clicked,this,[this,start]{
            const int clock[] = {0,180,300,600};
            start({{"type","create"},{"name",firstName_+" "+lastName_},
                   {"clock",clock[onlineClockChoice_->currentIndex()]}});
        });
        connect(join,&QPushButton::clicked,this,[this,start]{
            const QString code=onlineCodeField_->text().trimmed().toUpper();
            if(code.size()!=8){onlineLobbyInfo_->setText("A room code must have 8 characters.");return;}
            start({{"type","join"},{"name",firstName_+" "+lastName_},{"room",code}});
        });
        connect(reconnect,&QPushButton::clicked,this,[this,start]{
            QSettings settings("CHESS","CHESS Online");
            const QString key="player/"+(firstName_+" "+lastName_).toLower();
            const QString savedRoom=settings.value(key+"/room").toString();
            const QString savedToken=settings.value(key+"/token").toString();
            const QString savedHost=settings.value(key+"/host").toString();
            const QString savedPort=settings.value(key+"/port").toString();
            if(savedRoom.isEmpty()||savedToken.isEmpty()){
                onlineLobbyInfo_->setText("No saved room for this player. Create or join one first.");return;
            }
            if(!savedHost.isEmpty())onlineHostField_->setText(savedHost);
            if(!savedPort.isEmpty())onlinePortField_->setText(savedPort);
            start({{"type","reconnect"},{"room",savedRoom},{"token",savedToken}});
        });
    }

    void handleOnlineMessage(const QJsonObject& message) {
        const QString type=message.value("type").toString();
        if(type=="error") {
            onlineWaitingMove_=false;
            const QString error=message.value("message").toString();
            if(pages_->currentIndex()==ResultPage) {
                resultDetails_->setText("Online: "+error);
                resultPlayAgain_->setEnabled(true);
            }
            onlineLobbyInfo_->setText("Connection / server: "+error);
            note_->setText("Online: "+error);
            if(isOnline())refresh();
            return;
        }
        if(type=="disconnected") {
            onlineReady_=false;onlineWaitingMove_=false;
            onlineLobbyInfo_->setText("Disconnected. Use Reconnect Previous Room to resume.");
            if(isOnline()){
                note_->setText("Server connection lost. Return to the lobby to reconnect.");
                refresh();
            }
            return;
        }
        if(type=="joined") {
            onlineRoom_=message.value("room").toString();
            onlineToken_=message.value("token").toString();
            onlineColor_=message.value("color").toString()=="white"?Color::White:Color::Black;
            onlineRoomInfo_->setText("YOUR ROOM CODE:  "+onlineRoom_);
            onlineCodeField_->setText(onlineRoom_);
            QSettings settings("CHESS","CHESS Online");
            const QString key="player/"+(firstName_+" "+lastName_).toLower();
            settings.setValue(key+"/room",onlineRoom_);
            settings.setValue(key+"/token",onlineToken_);
            settings.setValue(key+"/host",onlineHostField_->text());
            settings.setValue(key+"/port",onlinePortField_->text());
            settings.sync();
            {const QSignalBlocker blocker(mode_);mode_->setCurrentIndex(OnlineMode);}
            flipped_=onlineColor_==Color::Black;
            selected_={-1,-1};hintFrom_={-1,-1};hintTo_={-1,-1};
            viewIndex_=-1;timeout_=false;puzzleSolved_=false;
            ++generation_;aiBusy_=false;
            pages_->setCurrentIndex(GamePage);
            onlineLobbyInfo_->setText("Connected to room "+onlineRoom_);
            note_->setText("Share the room code with your friend. Your color: "+message.value("color").toString());
            refresh();
            return;
        }
        if(type=="state") {
            if(onlineRoom_!=message.value("room").toString())return;
            // Zhamatsuyci miayn tarmacumy chpetq e maqri xaghacoghi yntrats vandaky.
            const QString incomingFen=message.value("fen").toString();
            const bool changed=incomingFen!=q(ChessNotation::toFen(game_.getState()));
            const bool wasFinished=gameOver();
            const bool priorReady=onlineReady_;
            const QString priorOutcome=onlineOutcome_;
            const int priorOffer=onlineDrawOfferedBy_;
            if(changed){
                // PGN-ov verakangnum enq qayleri patmutyuny` krknacucadrman/artahanman hamar. FEN-y pahestayin tarberak e.
                Game synced;
                std::string error;
                if(!ChessNotation::fromPgn(message.value("pgn").toString().toStdString(),synced,error)) {
                    GameState state;
                    if(!ChessNotation::fromFen(incomingFen.toStdString(),state,error)) {
                        onlineLobbyInfo_->setText("Invalid game state from server: "+q(error));return;
                    }
                    synced=Game(state);
                }
                game_=std::move(synced);
                selected_={-1,-1};hintFrom_={-1,-1};hintTo_={-1,-1};
                onlineWaitingMove_=false;
            }
            onlineWhiteName_=message.value("white").toString();
            onlineBlackName_=message.value("black").toString();
            onlineReady_=message.value("ready").toBool();
            onlineOutcome_=message.value("outcome").toString();
            // Erb erku xaghacoghn el hamadzaynum en noric xaghal, server-y uxarkum e nor
            // taxtak ev maqrum e nakhkin ardyunqy. Erku xaghacoghnerin veradardznum enq xaghi ej.
            if(wasFinished && !gameOver()) {
                resultDismissed_=false;
                if(resultPlayAgain_)resultPlayAgain_->setEnabled(true);
                if(pages_->currentIndex()==ResultPage)
                    pages_->setCurrentIndex(GamePage);
            }
            onlineDrawOfferedBy_=message.value("drawOfferedBy").toInt(-1);
            timeLimit_=message.value("clock").toInt();
            whiteTime_=message.value("whiteSeconds").toInt();
            blackTime_=message.value("blackSeconds").toInt();
            if(onlineDrawOfferedBy_!=priorOffer && onlineDrawOfferedBy_>=0 &&
               onlineDrawOfferedBy_!=(onlineColor_==Color::White?0:1)) {
                note_->setText("Your opponent has offered a draw. Accept or Decline in ONLINE MATCH.");
            } else if(priorReady!=onlineReady_ && !onlineReady_ && onlineOutcome_.isEmpty()) {
                note_->setText("Waiting for opponent or reconnection. Room: "+onlineRoom_);
            } else if(onlineOutcome_!=priorOutcome && !onlineOutcome_.isEmpty()) {
                note_->setText(onlineOutcome_);
            } else if(changed) {
                note_->setText("Move confirmed by the server.");
            }
            refresh();return;
        }
    }
    // Avartvats xaghic heto taxtaki ejy poxarinvum e ardyunqi parz ekranov.
    // Ditordi ev erku xaghacoghi rejimnerum cuyc enq haghtogh koghmyn,
    // voch te grancvats miak profili haghtanaky kam partutyuny.
    void buildResultPage() {
        resultBackdrop_=new GameOverBackdrop;
        auto* outer=new QVBoxLayout(resultBackdrop_);
        outer->setContentsMargins(42,28,42,38);
        outer->setSpacing(18);

        auto* top=new QHBoxLayout;
        auto* brand=new QLabel("♞  CHESS");
        brand->setObjectName("brand");
        top->addWidget(brand);
        top->addStretch();
        auto* tag=new QLabel("THE FINAL POSITION");
        tag->setObjectName("resultTopLabel");
        top->addWidget(tag);
        outer->addLayout(top);
        outer->addStretch(2);

        auto* center=new QHBoxLayout;
        center->addStretch();
        auto* card=new QFrame;
        card->setObjectName("resultCard");
        card->setMinimumWidth(520);
        card->setMaximumWidth(790);
        auto* content=new QVBoxLayout(card);
        content->setContentsMargins(54,46,54,46);
        content->setSpacing(17);

        auto* crown=new QLabel(QString::fromUtf8("♛"));
        crown->setObjectName("resultCrown");
        crown->setAlignment(Qt::AlignCenter);
        content->addWidget(crown);
        auto* heading=new QLabel("GAME OVER");
        heading->setObjectName("resultTitle");
        heading->setAlignment(Qt::AlignCenter);
        content->addWidget(heading);
        resultHeadline_=new QLabel("WELL PLAYED");
        resultHeadline_->setObjectName("resultHeadline");
        resultHeadline_->setAlignment(Qt::AlignCenter);
        resultHeadline_->setWordWrap(true);
        content->addWidget(resultHeadline_);
        resultMessage_=new QLabel;
        resultMessage_->setObjectName("resultMessage");
        resultMessage_->setAlignment(Qt::AlignCenter);
        resultMessage_->setWordWrap(true);
        content->addWidget(resultMessage_);
        resultDetails_=new QLabel;
        resultDetails_->setObjectName("resultDetails");
        resultDetails_->setAlignment(Qt::AlignCenter);
        resultDetails_->setWordWrap(true);
        content->addWidget(resultDetails_);
        content->addSpacing(14);

        auto* actions=new QHBoxLayout;
        actions->setSpacing(12);
        resultPlayAgain_=primaryButton("PLAY AGAIN");
        auto* review=smallButton("REVIEW BOARD");
        auto* home=smallButton("MAIN MENU");
        for(auto* action : {resultPlayAgain_,review,home}) {
            action->setMinimumHeight(50);
            actions->addWidget(action);
        }
        content->addLayout(actions);
        center->addWidget(card);
        center->addStretch();
        outer->addLayout(center);
        outer->addStretch(3);

        auto* footer=new QLabel("EVERY GAME TEACHES SOMETHING NEW.");
        footer->setObjectName("resultTopLabel");
        footer->setAlignment(Qt::AlignCenter);
        outer->addWidget(footer);
        pages_->addWidget(resultBackdrop_);

        connect(resultPlayAgain_,&QPushButton::clicked,this,[this] {
            if(isOnline()) {
                if(!onlineClient_ || !onlineClient_->isConnected()) {
                    resultDetails_->setText("Connection lost. Return to the online lobby to reconnect.");
                    return;
                }
                onlineClient_->send({{"type","rematch"}});
                resultPlayAgain_->setEnabled(false);
                resultDetails_->setText("Rematch requested. Waiting for your opponent to agree...");
                return;
            }
            if(mode_->currentIndex()==PuzzleMode)
                puzzleId_=(puzzleId_+1)%static_cast<int>(Puzzles::all().size());
            pages_->setCurrentIndex(GamePage);
            newGame();
        });
        connect(review,&QPushButton::clicked,this,[this] {
            // Avartvats partian nayelis avarti ekrany noric chenq bacum.
            resultDismissed_=true;
            pages_->setCurrentIndex(GamePage);
            refresh();
        });
        connect(home,&QPushButton::clicked,this,[this] {
            ++generation_;
            aiBusy_=false;
            if(isOnline())leaveOnline();
            pages_->setCurrentIndex(MenuPage);
        });
    }

    void showResultIfNeeded() {
        if(pages_->currentIndex()!=GamePage || viewIndex_>=0 ||
           !gameOver() || resultDismissed_ || !resultBackdrop_)return;

        enum class Mood {Win, Loss, Draw, Neutral};
        Mood mood=Mood::Draw;
        Color winner=Color::None;
        QString detail;

        if(mode_->currentIndex()==PuzzleMode && puzzleSolved_) {
            mood=Mood::Win;
            detail="Checkmate found! You solved the puzzle.";
        } else {
            const QString serverResult=onlineOutcome_.trimmed();
            const QString lower=serverResult.toLower();
            if(isOnline() && !serverResult.isEmpty()) {
                detail=serverResult;
                if(lower.startsWith("white wins"))winner=Color::White;
                else if(lower.startsWith("black wins"))winner=Color::Black;
            } else if(timeout_) {
                winner=opposite(game_.getCurrentTurn());
                detail=QString(winner==Color::White?"White":"Black")+" wins on time.";
            } else {
                const GameStatus status=game_.getGameStatus();
                if(status==GameStatus::Checkmate)
                    winner=opposite(game_.getCurrentTurn());
                detail=gameStatusText(game_);
            }
            if(winner==Color::None) {
                mood=Mood::Draw;
            } else if(mode_->currentIndex()==TwoPlayers ||
                      mode_->currentIndex()==SelfStudy ||
                      mode_->currentIndex()==AiVsAi) {
                mood=Mood::Neutral;
            } else {
                const Color human=isOnline()?onlineColor_:
                    (mode_->currentIndex()==TutorMode?Color::White:
                    side_->currentIndex()==0?Color::White:Color::Black);
                mood=winner==human?Mood::Win:Mood::Loss;
            }
        }

        QString headline,message;
        if(mode_->currentIndex()==PuzzleMode && puzzleSolved_) {
            headline="BRILLIANT MOVE!";
            message="Every puzzle you solve makes you a stronger chess player.";
        } else if(mood==Mood::Win) {
            headline="YOU WON!";
            message="Your strategy paid off. Enjoy your victory and keep aiming higher!";
        } else if(mood==Mood::Loss) {
            headline="A NEW CHANCE AWAITS";
            message="A loss is a lesson, not the end. Every great player learns one move at a time.";
        } else if(mood==Mood::Neutral) {
            headline=winner==Color::White?"WHITE WINS!":"BLACK WINS!";
            message="What a match! Every move helped shape the final result.";
        } else {
            headline="A WELL-FOUGHT DRAW";
            message="Two determined sides, one balanced result. Well played!";
        }
        resultHeadline_->setText(headline);
        resultMessage_->setText(message);
        resultDetails_->setText(detail);
        const bool celebrate=mood==Mood::Win || mood==Mood::Neutral;
        resultBackdrop_->setCelebration(celebrate);
        resultHeadline_->setProperty("outcome",mood==Mood::Loss?"loss":mood==Mood::Draw?"draw":"win");
        resultHeadline_->style()->unpolish(resultHeadline_);
        resultHeadline_->style()->polish(resultHeadline_);
        resultPlayAgain_->setEnabled(true);
        resultPlayAgain_->setText(isOnline()?"REQUEST REMATCH":
            mode_->currentIndex()==PuzzleMode?"NEXT PUZZLE":"PLAY AGAIN");
        pages_->setCurrentIndex(ResultPage);
    }

    void leaveOnline() {
        if(onlineClient_ && onlineClient_->isConnected())onlineClient_->leave();
        onlineReady_=false;
        onlineWaitingMove_=false;
        onlineOutcome_.clear();
        onlineColor_=Color::None;
        resultDismissed_=false;
        if(resultBackdrop_)resultBackdrop_->setCelebration(false);
    }

    GameOverBackdrop* resultBackdrop_=nullptr;
    QLabel *resultHeadline_=nullptr, *resultMessage_=nullptr, *resultDetails_=nullptr;
    QPushButton* resultPlayAgain_=nullptr;
    bool resultDismissed_=false;
    QStackedWidget* pages_=nullptr;
    QStackedWidget* legendSlides_=nullptr;
    QLabel* legendCounter_=nullptr;
    OnlineClient* onlineClient_=nullptr;
    QLineEdit *onlineHostField_=nullptr,*onlinePortField_=nullptr,*onlineCodeField_=nullptr;
    QComboBox* onlineClockChoice_=nullptr;
    QLabel *onlineLobbyInfo_=nullptr,*onlineRoomInfo_=nullptr,*onlineMatchInfo_=nullptr;
    QFrame* onlineCard_=nullptr;
    QString onlineRoom_,onlineToken_,onlineOutcome_,onlineWhiteName_,onlineBlackName_;
    Color onlineColor_=Color::None;
    bool onlineReady_=false,onlineWaitingMove_=false;
    int onlineDrawOfferedBy_=-1;
    QLineEdit *firstNameField_=nullptr,*lastNameField_=nullptr;
    QLabel *greeting_=nullptr,*playerPill_=nullptr,*topPlayerLabel_=nullptr,*bottomPlayerLabel_=nullptr;
    QString firstName_,lastName_;
    QLabel* topAvatar_=nullptr,*rivalPreview_=nullptr,*rivalName_=nullptr;
    QFrame* rivalCard_=nullptr;
    QComboBox *avatarChoice_=nullptr,*lessonChoice_=nullptr,*libraryTopic_=nullptr,*libraryGameChoice_=nullptr;
    QFrame* tutorCard_=nullptr;
    QTextEdit* tutorText_=nullptr;
    QTextBrowser* libraryText_=nullptr;
    QLineEdit* tutorQuestion_=nullptr;
    QPushButton* playFromHereButton_=nullptr;
    Game game_;
    std::array<std::array<ChessSquareButton*,8>,8> cells_{};
    QComboBox *mode_=nullptr,*side_=nullptr,*whiteLevel_=nullptr,*blackLevel_=nullptr;
    QComboBox *clockChoice_=nullptr,*theme_=nullptr;
    QLabel *status_=nullptr,*note_=nullptr,*whiteClock_=nullptr,*blackClock_=nullptr;
    QCheckBox* coach_=nullptr;
    QTextEdit* historyText_=nullptr;
    QProgressBar* evalBar_=nullptr;
    QLineEdit* fen_=nullptr;
    QTimer* ticker_=nullptr;
    Position selected_{-1,-1};
    Position hintFrom_{-1,-1},hintTo_{-1,-1};
    bool flipped_=false,aiBusy_=false,puzzleSolved_=false,timeout_=false,clockStarted_=false;
    int viewIndex_=-1,puzzleId_=0,generation_=0;
    int timeLimit_=0,whiteTime_=0,blackTime_=0;

    bool isOnline() const {return mode_->currentIndex()==OnlineMode;}
    bool gameOver() const {return timeout_||puzzleSolved_||(!onlineOutcome_.isEmpty()&&isOnline())||finished(game_.getGameStatus());}
    bool isAiTurn() const {
        if (mode_->currentIndex()==AiVsAi)return true;
        if (mode_->currentIndex()==TutorMode)return game_.getCurrentTurn()==Color::Black; // Usucanogh rejimum spitaknerov xaghum enq hesht AI-i dem.
        if (mode_->currentIndex()!=PlayVsAi)return false;
        const Color human=side_->currentIndex()==0?Color::White:Color::Black;
        return game_.getCurrentTurn()!=human;
    }
    int level() const {
        return (game_.getCurrentTurn()==Color::White?whiteLevel_:blackLevel_)->currentIndex()+1;
    }
    void newGame() {
        if(isOnline())return; // Online xaghy noric skselu iravunqn uni miayn server-y.
        resultDismissed_=false;
        if(resultPlayAgain_)resultPlayAgain_->setEnabled(true);
        ++generation_;aiBusy_=false;game_=Game();
        if(mode_->currentIndex()==PlayVsAi)flipped_=(side_->currentIndex()==1);
        else if(mode_->currentIndex()==TutorMode)flipped_=false;
        selected_={-1,-1};hintFrom_={-1,-1};viewIndex_=-1;
        timeout_=false;clockStarted_=false;puzzleSolved_=false;
        timeLimit_=clockChoice_->currentIndex()==0?0:clockChoice_->currentIndex()==1?180:clockChoice_->currentIndex()==2?300:600;
        whiteTime_=blackTime_=timeLimit_;
        if(mode_->currentIndex()==TutorMode) {
            showCurrentLesson();
            note_->setText("You play White against an easy AI. The tutor will explain each move.");
        }
        if(mode_->currentIndex()==PuzzleMode) {
            GameState puzzle;std::string error;
            if(ChessNotation::fromFen(Puzzles::all()[puzzleId_].fen,puzzle,error))game_=Game(puzzle);
            note_->setText(q(Puzzles::all()[puzzleId_].title)+" - Find mate in one.");
        } else note_->setText("Select a piece and a destination.");
        refresh();scheduleAi();
    }
    void refreshClocks() {
        // Ays tarrery ekranin gtnvum en hamapataskhanabar nerqevum ev verevum.
        const bool bottomWhite=!flipped_;
        const QString bottom=bottomWhite?"White":"Black";
        const QString top=bottomWhite?"Black":"White";
        const int bottomSeconds=bottomWhite?whiteTime_:blackTime_;
        const int topSeconds=bottomWhite?blackTime_:whiteTime_;
        whiteClock_->setText(bottom+": "+(timeLimit_?prettyTime(bottomSeconds):"No clock"));
        blackClock_->setText(top+": "+(timeLimit_?prettyTime(topSeconds):"No clock"));
        const int mode=mode_->currentIndex();
        if(mode==OnlineMode) {
            const QString bottomName=bottomWhite?onlineWhiteName_:onlineBlackName_;
            const QString topName=bottomWhite?onlineBlackName_:onlineWhiteName_;
            bottomPlayerLabel_->setText(bottom.toUpper()+"  ·  "+bottomName.toUpper());
            topPlayerLabel_->setText(top.toUpper()+"  ·  "+topName.toUpper());
        } else if(mode==PlayVsAi) {
            bottomPlayerLabel_->setText("♔   "+bottom.toUpper()+"  ·  "+firstName_.toUpper());
            topPlayerLabel_->setText(avatarChoice_->currentIndex()==0?"ARAM · YOUR AI RIVAL":"ANI · YOUR AI RIVAL");
        } else if(mode==AiVsAi) {
            bottomPlayerLabel_->setText("♔   AI  "+bottom.toUpper());
            topPlayerLabel_->setText("♚   AI  "+top.toUpper());
        } else if(mode==TutorMode) {
            bottomPlayerLabel_->setText("♔   "+firstName_.toUpper()+"  ·  LEARNING");
            topPlayerLabel_->setText("ANI · YOUR CHESS TUTOR");
        } else {
            bottomPlayerLabel_->setText("♔   "+bottom.toUpper());
            topPlayerLabel_->setText("♚   "+top.toUpper());
        }
        topAvatar_->setVisible(mode==PlayVsAi || mode==AiVsAi || mode==TutorMode);
        topPlayerLabel_->setVisible(mode==PlayVsAi || mode==AiVsAi || mode==TutorMode || mode==OnlineMode);
        rivalCard_->setVisible(mode==PlayVsAi || mode==AiVsAi || mode==TutorMode);
        const bool useAni=mode==TutorMode || (mode==PlayVsAi && avatarChoice_->currentIndex()==1);
        const QPixmap portrait(useAni?":/avatars/ani.jpg":":/avatars/aram.jpg");
        topAvatar_->setPixmap(portrait);
        rivalPreview_->setPixmap(portrait);
        rivalName_->setText(mode==TutorMode?"ANI · CHESS TUTOR":mode==AiVsAi?"AI VS AI · OPPONENT":
                            useAni?"ANI · FRIENDLY AI":"ARAM · STRATEGIC AI");
    }
    void refreshStatus() {
        if(isOnline()) {
            if(!onlineOutcome_.isEmpty())status_->setText(onlineOutcome_);
            else if(!onlineReady_)status_->setText("Waiting for opponent or reconnection...");
            else if(onlineWaitingMove_)status_->setText("Checking your move on the server...");
            else status_->setText(gameStatusText(game_)+(game_.getCurrentTurn()==onlineColor_?" · YOUR TURN":" · OPPONENT'S TURN"));
            return;
        }
        if(timeout_)status_->setText("Time is up - game over.");
        else if(puzzleSolved_)status_->setText("Puzzle solved! "+q(Puzzles::all()[puzzleId_].explanation));
        else if(viewIndex_>=0)status_->setText(QString("Replay: position %1 / %2").arg(viewIndex_).arg(game_.getMoveHistory().size()));
        else status_->setText(gameStatusText(game_)+(aiBusy_?" - AI thinking...":""));
    }
    void refresh() {
        const auto timeline = game_.getTimeline();
        const GameState& state = viewIndex_>=0?timeline[viewIndex_]:game_.getState();
        std::vector<Position> targets;
        if(viewIndex_<0 && isInsideBoard(selected_))targets=game_.getPossibleMovesFor(selected_);
        Position lastFrom{-1,-1},lastTo{-1,-1};
        int moveIndex = viewIndex_>=0?viewIndex_:static_cast<int>(game_.getMoveHistory().size());
        if(moveIndex>0) {
            const Move& last=game_.getMoveHistory()[moveIndex-1];lastFrom=last.from;lastTo=last.to;
        }
        for(int r=0;r<8;++r) for(int c=0;c<8;++c) {
            Position p=flipped_?Position{r,7-c}:Position{7-r,c};
            const Piece piece=state.board.squares[p.row][p.col];
            auto* button=cells_[r][c];
            button->setToolTip(q(ChessNotation::square(p)));
            const bool possible=std::find(targets.begin(),targets.end(),p)!=targets.end();
            const bool inCheck=piece.piece==PieceType::King &&
                piece.color==state.turn &&
                AttackDetector::isKingInCheck(state.board, state.turn);
            const QString coordinate=(c==0?QString::number(p.row+1):QString());
            button->setSquare(piece,(p.row+p.col)%2!=0,p==selected_,
                p==lastFrom||p==lastTo,possible,p==hintFrom_||p==hintTo_,
                inCheck,theme_->currentIndex(),coordinate);
        }
        refreshStatus();refreshClocks();
        tutorCard_->setVisible(mode_->currentIndex()==TutorMode);
        onlineCard_->setVisible(isOnline());
        if(isOnline() && onlineMatchInfo_){
            const QString opponent=onlineColor_==Color::White?onlineBlackName_:onlineWhiteName_;
            onlineMatchInfo_->setText("Room: "+onlineRoom_+"\nOpponent: "+(opponent.isEmpty()?"Waiting...":opponent)+
                "\n"+(onlineReady_?"Both players connected":"Match paused until both players reconnect")+
                "\n"+(onlineOutcome_.isEmpty()?"":onlineOutcome_));
        }
        playFromHereButton_->setVisible(viewIndex_>=0);
        const int evaluation=ChessAI::evaluate(state);
        evalBar_->setValue(std::clamp(50+evaluation/20,0,100));
        evalBar_->setFormat(QString("Static evaluation: %1%2").arg(evaluation>=0?"+":"").arg(evaluation/100.0,0,'f',2));
        QString history;
        const auto& moves=game_.getMoveHistory();
        for(std::size_t i=0;i<moves.size();++i) {
            const auto& position=timeline[i];
            if(position.turn==Color::White)history+=QString::number(position.fullmoveNumber)+". ";
            else if(i==0)history+=QString::number(position.fullmoveNumber)+"... ";
            history+=q(ChessNotation::san(position,moves[i]))+" ";
            if(position.turn==Color::Black)history+='\n';
        }
        historyText_->setPlainText(history);
        if(viewIndex_<0 && !fen_->hasFocus())fen_->setText(q(ChessNotation::toFen(game_.getState())));
        side_->setEnabled(mode_->currentIndex()==PlayVsAi);
        mode_->setEnabled(!isOnline());
        clockChoice_->setEnabled(!isOnline());
        showResultIfNeeded();
    }
    // Vandaki seghmumic heto stugum enq yndruny ev petq e tarmacnenq taxtaky.
    void squareClicked(int r,int c) {
        if(gameOver()||viewIndex_>=0||aiBusy_||isAiTurn())return;
        if(isOnline() && (!onlineReady_||!onlineClient_||!onlineClient_->isConnected()||
            onlineWaitingMove_||game_.getCurrentTurn()!=onlineColor_))return;
        const Position p=flipped_?Position{r,7-c}:Position{7-r,c};
        const Piece clicked=game_.getState().board.squares[p.row][p.col];
        if(clicked.color==game_.getCurrentTurn()) {
            selected_=selected_==p?Position{-1,-1}:p;
            hintFrom_={-1,-1};
            if(mode_->currentIndex()==TutorMode && isInsideBoard(selected_)) {
                const auto moves=game_.getPossibleMovesFor(selected_);
                tutorText_->setPlainText(q(ChessEducation::explainPiece(clicked.piece))+
                    "\n\nLegal destinations for this piece: "+QString::number(moves.size())+
                    ".\nNext: select one of the highlighted squares.");
            }
            refresh();return;
        }
        if(!isInsideBoard(selected_))return;
        const auto legal=game_.getLegalMoves(selected_);
        std::vector<Move> options;
        for(const auto& m:legal)if(m.to==p)options.push_back(m);
        if(options.empty()){note_->setText("Illegal move. Try a highlighted square.");return;}
        Move choice=options.front();
        if(options.size()>1) {
            QStringList types={"Queen","Rook","Bishop","Knight"};
            bool ok=false;
            QString selected=QInputDialog::getItem(this,"Pawn promotion","Promote to:",types,0,false,&ok);
            if(!ok)return;
            const PieceType type=selected=="Queen"?PieceType::Queen:selected=="Rook"?PieceType::Rook:selected=="Bishop"?PieceType::Bishop:PieceType::Knight;
            for(const auto& m:options)if(m.promotion==type){choice=m;break;}
        }
        if(mode_->currentIndex()==PuzzleMode&&ChessNotation::uci(choice)!=Puzzles::all()[puzzleId_].solutionUci) {
            note_->setText("Not quite. Find the checkmate in one move!");return;
        }
        if(isOnline()) {
            onlineWaitingMove_=true;
            const QString uci=q(ChessNotation::uci(choice));
            onlineClient_->send({{"type","move"},{"from",uci.left(2)},{"to",uci.mid(2,2)},
                                 {"promotion",uci.size()==5?uci.mid(4,1):QString()}});
            selected_={-1,-1};hintFrom_={-1,-1};hintTo_={-1,-1};
            note_->setText("Move sent. Waiting for server confirmation...");
            refresh();return;
        }
        const GameState before=game_.getState();
        const QString san=q(ChessNotation::san(before,choice));
        if(!game_.makeMove(choice))return;
        resultDismissed_=false;
        clockStarted_=true;selected_={-1,-1};hintFrom_={-1,-1};hintTo_={-1,-1};
        if(mode_->currentIndex()==PuzzleMode) {
            puzzleSolved_=true;note_->setText("Correct: "+san);
        } else if(mode_->currentIndex()==TutorMode) {
            const QString explanation=q(ChessEducation::explainMove(before,choice));
            tutorText_->setPlainText(explanation);
            note_->setText("Move played. Read the tutor explanation above.");
        } else if(coach_->isChecked())
            note_->setText(q(ChessCoach::explain(before,choice,2).message));
        else note_->setText("Played "+san);
        refresh();scheduleAi();
    }
    // AI-n hashvum e arandzin gorcyntacum, vor Qt-i patuhany chsarechi.
    void scheduleAi() {
        if (pages_->currentIndex() != GamePage || !isAiTurn() ||
            gameOver() || viewIndex_ >= 0 || aiBusy_)
            return;

        const int token = generation_;
        aiBusy_ = true;
        const GameState copy = game_.getState();
        const int d = mode_->currentIndex() == TutorMode ? 1 : level();
        refreshStatus();

        QTimer::singleShot(200, this, [this, token, copy, d] {
            if (token != generation_) return;

            auto* watcher = new QFutureWatcher<AiResult>(this);
            connect(watcher, &QFutureWatcher<AiResult>::finished, this,
                    [this, watcher, token] {
                const AiResult answer = watcher->result();
                watcher->deleteLater();
                if (token != generation_) return;

                aiBusy_ = false;
                if (answer.hasMove && !gameOver() && viewIndex_ < 0) {
                    const GameState before = game_.getState();
                    const QString san = q(ChessNotation::san(before, answer.move));
                    game_.makeMove(answer.move);
                    clockStarted_ = true;
                    if (mode_->currentIndex() == TutorMode) {
                        tutorText_->setPlainText(
                            "The computer replied.\n\n" +
                            q(ChessEducation::explainMove(before, answer.move)) +
                            "\n\nYour turn. Look for a strong reply.");
                        note_->setText("AI played " + san + " · Read the tutor explanation.");
                    } else note_->setText("AI played " + san);
                }

                refresh();
                if (isAiTurn() && !gameOver()) scheduleAi();
            });

            watcher->setFuture(QtConcurrent::run([copy, d] {
                return ChessAI::analyze(copy, {d, d == 4 ? 90000 : 60000, d == 1});
            }));
        });
    }

    // Hint-y aranc qayly katarelu cucadrum e AI-i arajarkats qayly.
    void showAnalysis(bool full) {
        if (isOnline() || gameOver() || aiBusy_ || viewIndex_ >= 0) return;

        const GameState copy = game_.getState();
        const AiResult a = ChessAI::analyze(copy, {full ? level() : 2, 60000, false});
        if (!a.hasMove) return;

        hintFrom_ = a.move.from;
        hintTo_ = a.move.to;
        QString message = QString("%1: %2 (%3), score %4%5")
            .arg(full ? "Best move" : "Hint")
            .arg(q(ChessNotation::san(copy, a.move)))
            .arg(q(ChessNotation::uci(a.move)))
            .arg(a.scoreWhite >= 0 ? "+" : "")
            .arg(a.scoreWhite / 100.0, 0, 'f', 2);

        if (full) {
            GameState lineState = copy;
            message += " | Line: ";
            for (const auto& m : a.line) {
                message += q(ChessNotation::san(lineState, m)) + " ";
                MoveExecutor::apply(lineState, m);
            }
            message += QString(" (%1 nodes)").arg(a.nodes);
        }

        note_->setText(message);
        if (mode_->currentIndex() == TutorMode)
            tutorText_->setPlainText(
                "The engine analyzed several continuations.\n" + message +
                "\nThis is an engine estimate, not a guaranteed result.");
        refresh();
    }
    void importFen() {
        if(isOnline())return;
        std::string error;GameState state;
        if(!ChessNotation::fromFen(fen_->text().trimmed().toStdString(),state,error)) {
            QMessageBox::warning(this,"Invalid FEN",q(error));return;
        }
        if(mode_->currentIndex()!=SelfStudy){const QSignalBlocker blocker(mode_);mode_->setCurrentIndex(SelfStudy);}
        ++generation_;game_=Game(state);aiBusy_=false;resultDismissed_=false;viewIndex_=-1;puzzleSolved_=false;timeout_=false;clockStarted_=false;
        selected_={-1,-1};hintFrom_={-1,-1};note_->setText("Custom FEN loaded - self study mode.");refresh();
    }
    void savePgnFile() {
        const QString filename=QFileDialog::getSaveFileName(this,"Save game","chess_game.pgn","PGN Files (*.pgn)");
        if(filename.isEmpty())return;
        QFile file(filename);
        if(!file.open(QIODevice::WriteOnly|QIODevice::Text)){
            QMessageBox::warning(this,"Save PGN","Cannot write file.");return;
        }
        const QString me=firstName_+" "+lastName_;
        QString white=me,black="Local player";
        if(isOnline()){white=onlineWhiteName_;black=onlineBlackName_;}
        else if(mode_->currentIndex()==PlayVsAi) {
            white=side_->currentIndex()==0?me:"Computer";
            black=side_->currentIndex()==0?"Computer":me;
        } else if(mode_->currentIndex()==AiVsAi) {
            white="AI White";black="AI Black";
        } else if(mode_->currentIndex()==PuzzleMode) {
            black="Puzzle";
        }
        // PGN vernagrerum mejberman nshanery ev nor toghery petq e ekranavorvel (escape).
        auto safeName=[](QString text){
            text.replace(QChar('"'),QChar(0x27));
            text.replace(QChar('\n'),QChar(' '));
            text.replace(QChar('\r'),QChar(' '));
            return text;
        };
        QTextStream output(&file);
        output<<q(ChessNotation::toPgn(game_,safeName(white).toStdString(),safeName(black).toStdString()));
        note_->setText("PGN saved: "+filename);
    }
    void openPgnFile() {
        if(isOnline())return;
        const QString filename=QFileDialog::getOpenFileName(this,"Load game",QString(),"PGN Files (*.pgn)");
        if(filename.isEmpty())return;
        QFile file(filename);
        if(!file.open(QIODevice::ReadOnly|QIODevice::Text)){QMessageBox::warning(this,"Open PGN","Cannot read file.");return;}
        const QString raw=QTextStream(&file).readAll();
        Game loaded;std::string error;
        if(!ChessNotation::fromPgn(raw.toStdString(),loaded,error)){QMessageBox::warning(this,"Invalid PGN",q(error));return;}
        if(mode_->currentIndex()!=SelfStudy){const QSignalBlocker blocker(mode_);mode_->setCurrentIndex(SelfStudy);}
        ++generation_;game_=std::move(loaded);aiBusy_=false;resultDismissed_=false;viewIndex_=-1;puzzleSolved_=false;timeout_=false;clockStarted_=false;
        selected_={-1,-1};hintFrom_={-1,-1};note_->setText("PGN loaded. Use Replay < / > to review moves.");refresh();
    }
};


static const char* style = R"QSS(
QWidget { background: #0b1323; color: #f2f0e9; font-family: "Segoe UI"; font-size: 12px; }

QFrame#resultCard { background: #172338; border: 1px solid #596378; border-radius: 26px; }
QLabel#resultTopLabel { color: #AEBDD0; font-size: 12px; font-weight: 700; }
QLabel#resultCrown { color: #E8C782; font-size: 74px; }
QLabel#resultTitle { color: #F7F2E8; font-size: 76px; font-weight: 800; }
QLabel#resultHeadline { color: #E8C782; font-size: 34px; font-weight: 800; }
QLabel#resultHeadline[outcome="loss"] { color: #A7C8E9; }
QLabel#resultHeadline[outcome="draw"] { color: #73D6B6; }
QLabel#resultMessage { color: #F4EDE1; font-size: 17px; }
QLabel#resultDetails { color: #AFC0D0; font-size: 13px; }

QWidget#introPage, QWidget#legendsPage, QWidget#welcomePage, QWidget#menuPage, QWidget#gamePage, QWidget#libraryPage { background: #0b1323; }
QLabel { background: transparent; }
QLabel#brand { color: #e8c782; font-size: 20px; font-weight: 750; }
QLabel#introTitle { color: #f7f2e8; font-size: 72px; font-weight: 800; }
QLabel#legendsTitle { color: #f7f2e8; font-size: 30px; font-weight: 800; }
QLabel#quoteText { color: #f1e7d3; font-size: 16px; font-style: italic; }
QLabel#quoteAuthor { color: #d8b57a; font-size: 12px; font-weight: 700; }
QLabel#legendBadge { color: #d3b780; font-size: 10px; font-weight: 750; }
QLabel#legendName { color: #f6efe4; font-size: 18px; font-weight: 800; }
QLabel#legendBio { color: #b5c0d0; font-size: 12px; }
QLabel#legendPortrait { background: #0e1a2e; border-radius: 12px; }
QFrame#legendArtFrame {background:#18253b;border:1px solid #4c566d;border-radius:20px;}
QLabel#legendPortraitLarge {background:transparent;}
QLabel#legendHeroName {color:#faf3df;font-size:42px;font-weight:800;}
QLabel#legendStory {color:#d3dce9;font-size:15px;line-height:1.5;}
QWidget#onlinePage {background:#0b1323;}
QFrame#quoteCard, QFrame#legendCard { background: #172338; border: 1px solid #39475b; border-radius: 18px; }
QLabel#heroTitle { color: #faf7ed; font-size: 37px; font-weight: 800; }
QLabel#heroDescription { color: #a8b2c3; font-size: 15px; }
QLabel#heroPieces { color: #d0ac6f; font-size: 78px; }
QLabel#eyebrow { color: #c5a878; font-size: 11px; font-weight: bold; }
QLabel#panelHeading { color: #f9f5eb; font-size: 24px; font-weight: bold; }
QLabel#statusText { color: #73d6b6; font-size: 15px; font-weight: 600; }
QLabel#helperText { color: #aab6c8; font-size: 12px; }
QLabel#subtleText { color: #9aa9bd; font-size: 12px; }
QLabel#sectionTitle { color: #c5a878; font-size: 11px; font-weight: 700; }
QLabel#cardIcon { color: #e8c782; font-size: 35px; }
QLabel#opponentName { color: #e8c782; font-size: 15px; font-weight: 750; }
QLabel#opponentAvatar { background: #172338; border: 2px solid #b99c65; border-radius: 12px; }
QTextBrowser#libraryReader { background: #111d30; border: 1px solid #32435d; border-radius: 13px; padding: 10px; }
QLabel#cardTitle { color: #f8f5ed; font-size: 17px; font-weight: 750; }
QLabel#playerPill, QLabel#clockPill { background: #1d2a3d; color: #e8c782; border: 1px solid #344258; border-radius: 12px; padding: 10px 14px; font-weight: bold; }
QFrame#registerCard, QFrame#settingsCard, QFrame#modeCard, QFrame#tutorCard, QFrame#rivalCard { background: #172338; border: 1px solid #314057; border-radius: 18px; }
QFrame#boardShell { background: #1d293b; border: 1px solid #526074; border-radius: 9px; }
QWidget#boardBox { background: #1d293b; }
QScrollArea#panelScroll { background: transparent; border: none; }
QWidget#sidebarPanel { background: #0b1323; }
QLineEdit,QComboBox,QTextEdit { background: #101a2b; color: #f3f0e7; border: 1px solid #35435c; border-radius: 9px; padding: 9px 11px; selection-background-color: #c4a56c; }
QLineEdit:focus,QComboBox:focus,QTextEdit:focus { border: 1px solid #c5aa77; }
QComboBox::drop-down { border: none; width: 20px; }
QComboBox QAbstractItemView { background: #172338; color: #fff; selection-background-color: #3d5565; }
QPushButton { background: #223047; color: #f4f0e7; border: 1px solid #34455d; border-radius: 9px; padding: 8px 11px; font-weight: 600; }
QPushButton:hover { background: #30435d; border-color: #71809a; }
QPushButton:pressed { background: #0f1d2e; }
QPushButton:disabled { background: #172133; color: #6b7789; }
QPushButton[primary="true"] { background: #c4a36c; color: #182234; border: 1px solid #d9b883; font-weight: 800; }
QPushButton[primary="true"]:hover { background: #ebc88d; }
QCheckBox { spacing: 9px; color: #c9d2df; }
QCheckBox::indicator { width: 16px; height: 16px; }
QProgressBar { background: #26354a; border: 1px solid #45546a; border-radius: 7px; color: #ffffff; text-align: center; font-weight: bold; }
QProgressBar::chunk { background: #39aa88; border-radius: 6px; }
QScrollBar:vertical { background: #101a2b; width: 9px; border: none; }
QScrollBar::handle:vertical { background: #40516c; border-radius: 4px; min-height: 24px; }
)QSS";

int main(int argc,char** argv) {
    QApplication app(argc,argv);
    app.setStyle("Fusion");
    app.setStyleSheet(style);
    ChessWindow window;
    window.show();
    return app.exec();
}
