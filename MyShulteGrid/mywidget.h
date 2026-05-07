#ifndef MYWIDGET_H
#define MYWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QGridLayout>
#include <QElapsedTimer>
#include <QTimer>

#include <QComboBox>
#include <QTextToSpeech>
#include <QSoundEffect>

class MyWidget : public QWidget
{
    Q_OBJECT

public:
    MyWidget(QWidget *parent = 0);
    ~MyWidget();

private slots:
    void startButtonClicked();
    void schulteButtonClicked();
    void changeTime();
    void onComboBoxChanged(int index);
    void stopButtonClicked();

private:
    QLabel *timeLabel = new QLabel;
    QPushButton *startButton = new QPushButton;
    QComboBox *comboBox = new QComboBox;
    QPushButton *stopButton = new QPushButton;
    QGridLayout *gridLayout = nullptr;
    QList<QPushButton*> buttonList;
    QTimer timer;
    QElapsedTimer elapsedTimer;
    int n = 3;
    int order = 1;
    QTextToSpeech *speaker;


    QSoundEffect *correctSound;
    QSoundEffect *errorSound;

    qint64 accumulatedTime = 0;
    bool isPaused = false;

    void generateGridButtons(QGridLayout *gridLayout, int n);
    void resetGame();
    void showCelebrationDialog(const QString& score);
};

#endif // MYWIDGET_H
