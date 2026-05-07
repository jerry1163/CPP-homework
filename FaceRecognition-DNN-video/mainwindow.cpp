#include "mainwindow.h"
#include <QDebug>
#include <QPainter>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // ================= 初始化状态 =================
    isAttendanceActive = false;

    // ================= UI 排版 =================
    this->resize(1100, 750);

    QWidget *centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);

    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

    // ---- 上半部分：左边视频，右边考勤 ----
    QHBoxLayout *topLayout = new QHBoxLayout();

    videoLabel = new QLabel(this);
    videoLabel->setAlignment(Qt::AlignCenter);
    videoLabel->setStyleSheet("background-color: black;");
    topLayout->addWidget(videoLabel, 4);

    QVBoxLayout *attendanceLayout = new QVBoxLayout();

    btnAttendance = new QPushButton("▶️ 开始考勤", this);
    btnAttendance->setMinimumHeight(45);
    // 默认是绿色的开始按钮
    btnAttendance->setStyleSheet("font-size: 18px; font-weight: bold; background-color: #67C23A; color: white; border-radius: 5px;");
    connect(btnAttendance, &QPushButton::clicked, this, &MainWindow::toggleAttendance);

    listAttendance = new QListWidget(this);
    listAttendance->setStyleSheet("font-size: 15px; background-color: #f4f4f4; border-radius: 5px; padding: 5px;");
    listAttendance->addItem("系统就绪，等待开始考勤...");

    attendanceLayout->addWidget(btnAttendance);
    attendanceLayout->addWidget(listAttendance);

    topLayout->addLayout(attendanceLayout, 1); // 把右侧考勤区装进大布局
    mainLayout->addLayout(topLayout, 1);

    // ---- 下半部分：双层控制台 ----
    QVBoxLayout *controlPanel = new QVBoxLayout();

    QHBoxLayout *row1Layout = new QHBoxLayout();
    QPushButton *btnCapture = new QPushButton("📷 拍照保存", this);
    btnCapture->setMinimumHeight(30);
    btnCapture->setStyleSheet("font-size: 14px; font-weight: bold;");
    connect(btnCapture, &QPushButton::clicked, this, &MainWindow::savePhoto);

    cbCrown = new QCheckBox("👑 戴皇冠", this);
    cbCrown->setStyleSheet("font-size: 14px; font-weight: bold; color: #E6A23C;");

    cbBlurStrangers = new QCheckBox("🥷 陌生人打码", this);
    cbBlurStrangers->setStyleSheet("font-size: 14px; font-weight: bold; color: #F56C6C;");

    QLabel *lblBrightness = new QLabel("亮度:", this);
    sliderBrightness = new QSlider(Qt::Horizontal, this);
    sliderBrightness->setRange(-100, 100);
    sliderBrightness->setValue(0);

    QLabel *lblContrast = new QLabel("对比度:", this);
    sliderContrast = new QSlider(Qt::Horizontal, this);
    sliderContrast->setRange(10, 300);
    sliderContrast->setValue(100);

    row1Layout->addWidget(btnCapture);
    row1Layout->addSpacing(15);
    row1Layout->addWidget(cbCrown);
    row1Layout->addSpacing(15);
    row1Layout->addWidget(cbBlurStrangers);
    row1Layout->addSpacing(20);
    row1Layout->addWidget(lblBrightness);
    row1Layout->addWidget(sliderBrightness);
    row1Layout->addSpacing(15);
    row1Layout->addWidget(lblContrast);
    row1Layout->addWidget(sliderContrast);

    QHBoxLayout *row2Layout = new QHBoxLayout();

    QLabel *lblDetect = new QLabel("🧐 找脸严格度(检测):", this);
    sliderDetectThresh = new QSlider(Qt::Horizontal, this);
    sliderDetectThresh->setRange(10, 95);
    sliderDetectThresh->setValue(50);

    QLabel *lblRec = new QLabel("🧬 认人严格度(识别):", this);
    sliderRecognizeThresh = new QSlider(Qt::Horizontal, this);
    sliderRecognizeThresh->setRange(10, 90);
    sliderRecognizeThresh->setValue(36);

    row2Layout->addWidget(lblDetect);
    row2Layout->addWidget(sliderDetectThresh);
    row2Layout->addSpacing(40);
    row2Layout->addWidget(lblRec);
    row2Layout->addWidget(sliderRecognizeThresh);

    controlPanel->addLayout(row1Layout);
    controlPanel->addLayout(row2Layout);
    mainLayout->addLayout(controlPanel);
    // ===============================================

    // 使用相对路径加载模型和图片资源，请将以下文件放在可执行文件同目录下：
    //   - face_detection_yunet_2023mar.onnx (人脸检测模型)
    //   - face_recognition_sface_2021dec.onnx (人脸识别模型)
    //   - person1.jpg, person2.jpg (注册人脸照片)
    //   - crown.png (皇冠贴图，可选)
    QString basePath = "./";

    detector = cv::FaceDetectorYN::create((basePath + "face_detection_yunet_2023mar.onnx").toStdString(), "", cv::Size(320, 320), 0.5f, 0.3f, 5000);
    faceRecognizer = cv::FaceRecognizerSF::create((basePath + "face_recognition_sface_2021dec.onnx").toStdString(), "");

    // 注册人脸：请将你自己的照片放在可执行文件同目录下，并修改下面的文件名和姓名
    enrollFace("person1", basePath + "person1.jpg");
    enrollFace("person2", basePath + "person2.jpg");

    if (!crownImage.load(basePath + "crown.png")) {
        qDebug() << "⚠️ 没找到皇冠图片！请确保路径里有 crown.png";
    }

    capture.open(0);
    if (!capture.isOpened()) {
        qDebug() << "糟糕，摄像头打开失败！";
        videoLabel->setText("无法打开摄像头！");
        videoLabel->setStyleSheet("color: white; font-size: 24px;");
        return;
    }

    timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::readFrame);
    timer->start(33);
}

MainWindow::~MainWindow()
{
    capture.release();
}


void MainWindow::toggleAttendance()
{
    isAttendanceActive = !isAttendanceActive;

    if (isAttendanceActive) {

        btnAttendance->setText("⏹️ 结束考勤");
        btnAttendance->setStyleSheet("font-size: 18px; font-weight: bold; background-color: #F56C6C; color: white; border-radius: 5px;");
        listAttendance->insertItem(0, "🟢 === 开始考勤记录 ===");
    } else {

        btnAttendance->setText("▶️ 开始考勤");
        btnAttendance->setStyleSheet("font-size: 18px; font-weight: bold; background-color: #67C23A; color: white; border-radius: 5px;");
        listAttendance->insertItem(0, "🔴 === 考勤已结束 ===");
    }
}

void MainWindow::readFrame()
{
    capture.read(currentFrame);
    if (currentFrame.empty()) return;

    int brightness = sliderBrightness->value();
    double contrast = sliderContrast->value() / 100.0;
    double beta = brightness + 128.0 * (1.0 - contrast);

    cv::Mat adjustedFrame;
    cv::convertScaleAbs(currentFrame, adjustedFrame, contrast, beta);

    cv::Mat rgbFrame;
    cv::cvtColor(adjustedFrame, rgbFrame, cv::COLOR_BGR2RGB);

    float currentDetectThresh = sliderDetectThresh->value() / 100.0f;
    detector->setScoreThreshold(currentDetectThresh);

    detector->setInputSize(rgbFrame.size());
    cv::Mat faces;
    detector->detect(rgbFrame, faces);

    QList<FaceInfo> detectedFaces;
    double currentRecognizeThresh = sliderRecognizeThresh->value() / 100.0;

    for (int i = 0; i < faces.rows; i++) {
        cv::Mat aligned_face, feature;
        faceRecognizer->alignCrop(rgbFrame, faces.row(i), aligned_face);
        faceRecognizer->feature(aligned_face, feature);

        QString bestName = "陌生人";
        double maxScore = 0.0;

        for (auto it = registeredFaces.begin(); it != registeredFaces.end(); ++it) {
            double score = faceRecognizer->match(it.value(), feature, cv::FaceRecognizerSF::DisType::FR_COSINE);
            if (score > maxScore) {
                maxScore = score;
                if (score >= currentRecognizeThresh) {
                    bestName = it.key();
                }
            }
        }

        cv::Rect faceRect(int(faces.at<float>(i, 0)), int(faces.at<float>(i, 1)),
                          int(faces.at<float>(i, 2)), int(faces.at<float>(i, 3)));
        faceRect = faceRect & cv::Rect(0, 0, rgbFrame.cols, rgbFrame.rows);

        detectedFaces.append({faceRect, bestName});

        if (bestName == "陌生人" && cbBlurStrangers->isChecked() && faceRect.width > 0 && faceRect.height > 0) {
            cv::Mat roi = rgbFrame(faceRect);
            cv::GaussianBlur(roi, roi, cv::Size(71, 71), 0);
        }
    }

    QImage img((const unsigned char*)(rgbFrame.data), rgbFrame.cols, rgbFrame.rows, rgbFrame.step, QImage::Format_RGB888);
    QPainter painter(&img);
    QFont font = painter.font();
    font.setPointSize(20);
    font.setBold(true);
    painter.setFont(font);

    for (const auto& f : detectedFaces) {
        if (f.name == "陌生人") {
            painter.setPen(QPen(Qt::red, 3));
        } else {
            painter.setPen(QPen(Qt::green, 3));

            if (isAttendanceActive) {
                QDateTime now = QDateTime::currentDateTime();
                if (!lastSeenTime.contains(f.name) || lastSeenTime[f.name].secsTo(now) > 10) {
                    lastSeenTime[f.name] = now;
                    QString log = QString("[%1] %2 签到成功 ✅").arg(now.toString("hh:mm:ss")).arg(f.name);
                    listAttendance->insertItem(0, log);
                }
            }
        }

        painter.drawRect(f.rect.x, f.rect.y, f.rect.width, f.rect.height);
        painter.drawText(f.rect.x, f.rect.y - 10, f.name);

        if (cbCrown->isChecked() && !crownImage.isNull()) {
            int crownW = f.rect.width * 1.2;
            int crownH = crownImage.height() * crownW / crownImage.width();
            int crownX = f.rect.x - (crownW - f.rect.width) / 2;
            int crownY = f.rect.y - crownH * 0.5;
            painter.drawImage(QRect(crownX, crownY, crownW, crownH), crownImage);
        }
    }

    painter.end();
    lastProcessedImage = img.copy();
    videoLabel->setPixmap(QPixmap::fromImage(img).scaled(videoLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void MainWindow::enrollFace(const QString& name, const QString& imagePath)
{
    QImage qimg;
    if (!qimg.load(imagePath)) {
        qDebug() << " 无法加载图片，请检查名字或路径：" << imagePath;
        return;
    }

    qimg = qimg.convertToFormat(QImage::Format_RGB888);
    cv::Mat img = QImage2Mat(qimg);
    detector->setInputSize(img.size());

    cv::Mat faces;
    detector->detect(img, faces);

    if (faces.rows < 1) {
        qDebug() << "️ 未能在图片中检测到人脸：" << name;
        return;
    }

    cv::Mat aligned_face, feature;
    faceRecognizer->alignCrop(img, faces.row(0), aligned_face);
    faceRecognizer->feature(aligned_face, feature);

    registeredFaces.insert(name, feature.clone());
    qDebug() << " 成功录入人脸特征：" << name;
}

cv::Mat MainWindow::QImage2Mat(QImage image)
{
    cv::Mat mat;
    switch (image.format())
    {
    case QImage::Format_RGB888:
        mat = cv::Mat(image.height(), image.width(), CV_8UC3, (void *)image.constBits(), image.bytesPerLine());
        cv::cvtColor(mat, mat, cv::COLOR_RGB2BGR);
        break;
    case QImage::Format_ARGB32:
    case QImage::Format_RGB32:
        mat = cv::Mat(image.height(), image.width(), CV_8UC4, (void *)image.constBits(), image.bytesPerLine());
        break;
    default:
        QImage conv = image.convertToFormat(QImage::Format_RGB888);
        mat = cv::Mat(conv.height(), conv.width(), CV_8UC3, (void *)conv.constBits(), conv.bytesPerLine());
        cv::cvtColor(mat, mat, cv::COLOR_RGB2BGR);
        break;
    }
    return mat.clone();
}

QImage MainWindow::Mat2QImage(const cv::Mat &mat)
{
    if (mat.type() == CV_8UC3)
    {
        const uchar *pSrc = (const uchar *)mat.data;
        QImage image(pSrc, mat.cols, mat.rows, mat.step, QImage::Format_RGB888);
        return image.rgbSwapped();
    }
    else if (mat.type() == CV_8UC1)
    {
        const uchar *pSrc = (const uchar *)mat.data;
        QImage image(pSrc, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
        return image.copy();
    }
    return QImage();
}

void MainWindow::savePhoto()
{
    if (lastProcessedImage.isNull()) {
        qDebug() << "画面为空，无法保存！";
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(this, "保存帅照", "人脸抓拍.jpg", "图片文件 (*.jpg)");

    if (!fileName.isEmpty()) {
        lastProcessedImage.save(fileName);
        qDebug() << " 照片已成功保存至：" << fileName;
    }
}
