#include <QApplication>
#include <QWidget>
#include <QScreen>
#include <QGuiApplication>
#include <Audio\Widget\AudioMainWidget\AudioMainWgt.h>

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);

    auto centerWindow = [](QWidget* widget)
        {
            QScreen* screen = QGuiApplication::primaryScreen();
            QRect screenRect = screen->availableGeometry();

            // 创建一个代表窗口几何尺寸的矩形
            QRect windowRect = widget->frameGeometry();

            // 将该矩形的中心移动到屏幕矩形的中心
            windowRect.moveCenter(screenRect.center());

            // 移动窗口到计算后的左上角坐标
            widget->move(windowRect.topLeft());
        };

    QSize MainWidgetSize(1500, 850);

    AudioMainWgt* pAudioMainWidget = new AudioMainWgt(nullptr);
    pAudioMainWidget->resize(MainWidgetSize);
    centerWindow(pAudioMainWidget);
    pAudioMainWidget->show();


    return a.exec();
}