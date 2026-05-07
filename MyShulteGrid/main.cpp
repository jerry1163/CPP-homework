#include "mywidget.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setFont(QFont("Microsoft Yahei",32,QFont::Bold));

    MyWidget w;
    w.show();

    return a.exec();
}
