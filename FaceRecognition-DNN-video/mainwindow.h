#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QTimer>
#include <QImage>
#include <QMap>
#include <QString>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSlider>
#include <QFileDialog>
#include <QCheckBox>
#include <QListWidget>
#include <QDateTime>
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <opencv2/objdetect.hpp>

struct FaceInfo {
    cv::Rect rect;
    QString name;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void readFrame();
    void savePhoto();
    void toggleAttendance();

private:
    QLabel *videoLabel;
    QListWidget *listAttendance;

    QPushButton *btnAttendance;
    bool isAttendanceActive;

    QTimer *timer;
    cv::VideoCapture capture;
    cv::Mat currentFrame;
    QImage lastProcessedImage;

    QSlider *sliderBrightness;
    QSlider *sliderContrast;
    QCheckBox *cbCrown;
    QCheckBox *cbBlurStrangers;

    QSlider *sliderDetectThresh;
    QSlider *sliderRecognizeThresh;
    QImage crownImage;

    cv::Ptr<cv::FaceDetectorYN> detector;
    cv::Ptr<cv::FaceRecognizerSF> faceRecognizer;
    QMap<QString, cv::Mat> registeredFaces;
    QMap<QString, QDateTime> lastSeenTime;

    cv::Mat QImage2Mat(QImage image);
    QImage Mat2QImage(const cv::Mat &mat);
    void enrollFace(const QString& name, const QString& imagePath);
};

#endif // MAINWINDOW_H
