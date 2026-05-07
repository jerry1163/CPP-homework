#include "mywidget.h"
#include <QApplication>
#include <QRandomGenerator>
#include <QMessageBox>
#include <QDebug>
#include <QDir>
#include <QFile>


#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QDialog>
#include <QPixmap>

MyWidget::MyWidget(QWidget *parent) : QWidget(parent)
{
    this->resize(560, 560);


    this->setWindowTitle("舒尔特方格游戏");


    this->setWindowIcon(QPixmap("ShulteGrid.png"));

    QVBoxLayout *verticalLayout = new QVBoxLayout;
    QHBoxLayout *horizontalLayout = new QHBoxLayout;
    gridLayout = new QGridLayout;
    this->setLayout(verticalLayout);

    verticalLayout->setContentsMargins(10, 10, 10, 10);
    verticalLayout->addLayout(horizontalLayout);
    verticalLayout->addLayout(gridLayout);

    timeLabel->setText("0.0");
    timeLabel->setAlignment(Qt::AlignCenter);
    timeLabel->setStyleSheet("background-color:rgb(255,128,128);");
    horizontalLayout->addWidget(timeLabel);


    comboBox->addItem("3");
    comboBox->addItem("4");
    comboBox->addItem("5");
    comboBox->addItem("6");
    horizontalLayout->addWidget(comboBox);

    startButton->setText("Start");
    startButton->setStyleSheet("background-color:rgb(128,255,128);");
    horizontalLayout->addWidget(startButton);

    stopButton->setText("停止游戏");
    stopButton->setEnabled(false);
    horizontalLayout->addWidget(stopButton);


    speaker = new QTextToSpeech(this);


    correctSound = new QSoundEffect(this);
    errorSound = new QSoundEffect(this);


    // 使用相对路径加载音频文件，请将 correct.wav 和 error.wav 放在可执行文件同目录下
    // 如果你的资源文件位置不同，请修改下面的路径
    QString correctPath = "correct.wav";
    QString errorPath = "error.wav";

    correctSound->setSource(QUrl::fromLocalFile(correctPath));
    errorSound->setSource(QUrl::fromLocalFile(errorPath));


    correctSound->setVolume(0.8f);
    errorSound->setVolume(0.8f);


    connect(startButton, &QPushButton::clicked, this, &MyWidget::startButtonClicked);
    connect(&timer, &QTimer::timeout, this, &MyWidget::changeTime);
    connect(comboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MyWidget::onComboBoxChanged);
    connect(stopButton, &QPushButton::clicked, this, &MyWidget::stopButtonClicked);


    generateGridButtons(gridLayout, n);
}

MyWidget::~MyWidget()
{
    delete speaker;
    delete correctSound;
    delete errorSound;
}

void MyWidget::generateGridButtons(QGridLayout *gridLayout, int n)
{
    foreach(QPushButton* btn, buttonList)
    {
        delete btn;
    }

    buttonList.clear();

    QPushButton *schulteButton;
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            schulteButton = new QPushButton();
            buttonList.append(schulteButton);
            schulteButton->setText(QString::number(i * n + j + 1));
            schulteButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
            schulteButton->setStyleSheet("background-color:rgb(212,212,212)");
            schulteButton->setEnabled(false);
            connect(schulteButton, &QPushButton::clicked, this, &MyWidget::schulteButtonClicked);
            gridLayout->addWidget(schulteButton, i, j);
        }
    }
}

void MyWidget::startButtonClicked()
{
    int length = n * n;
    int a[length];
    for (int i = 0; i < length; i++) a[i] = i + 1;

    for(int i = 0; i < length; i++)
    {
        int r = QRandomGenerator::global()->bounded(0, length - 1);
        int temp = a[i];
        a[i] = a[r];
        a[r] = temp;
    }

    for (int i = 0; i < length; i++)
    {
        buttonList[i]->setEnabled(true);
        buttonList[i]->setText(QString::number(a[i]));
    }

    order = 1;

    accumulatedTime = 0;
    isPaused = false;

    timer.start(100);
    elapsedTimer.start();

    startButton->setEnabled(false);
    comboBox->setEnabled(false);
    stopButton->setEnabled(true);
    stopButton->setText("停止游戏");
}

void MyWidget::schulteButtonClicked()
{
    QPushButton* button = dynamic_cast<QPushButton*>(sender());
    if (!button) return;

    int buttonOrder = button->text().toInt();

    if (buttonOrder == order) // 按对了
    {

        foreach(QPushButton* btn, buttonList)
        {
            btn->setStyleSheet("background-color:rgb(212,212,212)");
        }
        button->setStyleSheet("background-color:rgb(0,255,0)");


        correctSound->play();


        if (order == n * n)
        {
            timer.stop();
            qint64 finalTimeSegment = elapsedTimer.elapsed();
            double totalScore = (accumulatedTime + finalTimeSegment) / 1000.0;
            QString totalScoreString = QString::number(totalScore, 'f', 1);

            foreach(QPushButton* btn, buttonList)
            {
                btn->setStyleSheet("background-color:rgb(212,212,212)");
                btn->setEnabled(false);
            }

            QString scoreString = totalScoreString + "秒，恭喜你！";
            speaker->say("游戏结束，用时" + totalScoreString + "秒");


            showCelebrationDialog(scoreString);

            resetGame();
        }

        order += 1;
    }
    else
    {

        errorSound->play();


        button->setStyleSheet("background-color:rgb(255,0,0)");
        QTimer::singleShot(200, this, [button]() {
            if (button) {
                if (button->styleSheet().indexOf("rgb(0,255,0)") == -1) {
                    button->setStyleSheet("background-color:rgb(212,212,212)");
                }
            }
        });
    }
}

void MyWidget::changeTime()
{
    qint64 currentTimeSegment = elapsedTimer.elapsed();
    double totalTimePassed = (accumulatedTime + currentTimeSegment) / 1000.0;
    timeLabel->setText(QString::number(totalTimePassed, 'f', 1));
}

void MyWidget::onComboBoxChanged(int index)
{
    int newN = comboBox->currentText().toInt();
    if (newN == this->n) return;

    this->n = newN;
    generateGridButtons(gridLayout, this->n);
    resetGame();
}

void MyWidget::stopButtonClicked()
{
    if (!isPaused)
    {
        timer.stop();
        accumulatedTime += elapsedTimer.elapsed();
        isPaused = true;

        foreach(QPushButton* btn, buttonList) {
            btn->setEnabled(false);
        }

        stopButton->setText("继续游戏");
        speaker->say("游戏已暂停");
    }
    else
    {
        elapsedTimer.start();
        timer.start(100);
        isPaused = false;

        foreach(QPushButton* btn, buttonList) {
            btn->setEnabled(true);
        }

        stopButton->setText("停止游戏");
        speaker->say("游戏继续");
    }
}

void MyWidget::resetGame()
{
    timer.stop();
    timeLabel->setText("0.0");
    order = 1;

    accumulatedTime = 0;
    isPaused = false;

    startButton->setEnabled(true);
    comboBox->setEnabled(true);
    stopButton->setEnabled(false);
    stopButton->setText("停止游戏");

    foreach(QPushButton* btn, buttonList)
    {
        btn->setStyleSheet("background-color:rgb(212,212,212)");
        btn->setEnabled(false);
    }
}


void MyWidget::showCelebrationDialog(const QString& score)
{
    QDialog *celebrationDialog = new QDialog(this);
    celebrationDialog->setWindowTitle("恭喜完成！");
    celebrationDialog->setFixedSize(400, 450);
    celebrationDialog->setStyleSheet("background-color: #fff0f5; border: 3px solid gold;");

    QVBoxLayout *layout = new QVBoxLayout(celebrationDialog);


    QLabel *imageLabel = new QLabel();
    // 使用相对路径加载庆祝图片，请将 celebration.jpg 放在可执行文件同目录下
    QString imagePath = "celebration.jpg";
    QPixmap pixmap(imagePath);

    if (!pixmap.isNull()) {
        pixmap = pixmap.scaled(300, 300, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        imageLabel->setPixmap(pixmap);
        imageLabel->setAlignment(Qt::AlignCenter);
    } else {
        imageLabel->setText("🎉 恭喜！ 🎉");
        imageLabel->setStyleSheet("font-size: 48px; color: gold;");
        imageLabel->setAlignment(Qt::AlignCenter);
        qDebug() << "庆祝图片加载失败，路径:" << imagePath;
    }


    QLabel *scoreLabel = new QLabel(score);
    scoreLabel->setAlignment(Qt::AlignCenter);
    scoreLabel->setStyleSheet("font-size: 24px; color: red; font-weight: bold; margin: 10px;");

    QPushButton *closeButton = new QPushButton("再玩一次");
    closeButton->setStyleSheet("QPushButton {"
                               "background-color: #4CAF50;"
                               "color: white;"
                               "font-size: 18px;"
                               "padding: 10px;"
                               "border-radius: 5px;"
                               "margin: 10px;"
                               "}"
                               "QPushButton:hover {"
                               "background-color: #45a049;"
                               "}");

    layout->addWidget(imageLabel);
    layout->addWidget(scoreLabel);
    layout->addWidget(closeButton);


    connect(closeButton, &QPushButton::clicked, celebrationDialog, &QDialog::accept);


    celebrationDialog->exec();
    delete celebrationDialog;
}
