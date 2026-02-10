#include "mainwindow.h"

#include <QApplication>
#include <QFont>
#include <QPalette>
#include <QColor>
#include <QMessageBox>
#include <exception>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    try {
        // 다크 테마 설정
        QPalette darkPalette;
        darkPalette.setColor(QPalette::Window, QColor(30, 30, 30));
        darkPalette.setColor(QPalette::WindowText, QColor(204, 204, 204));
        darkPalette.setColor(QPalette::Base, QColor(37, 37, 37));
        darkPalette.setColor(QPalette::AlternateBase, QColor(45, 45, 45));
        darkPalette.setColor(QPalette::ToolTipBase, QColor(50, 50, 50));
        darkPalette.setColor(QPalette::ToolTipText, QColor(204, 204, 204));
        darkPalette.setColor(QPalette::Text, QColor(204, 204, 204));
        darkPalette.setColor(QPalette::Button, QColor(55, 55, 55));
        darkPalette.setColor(QPalette::ButtonText, QColor(204, 204, 204));
        darkPalette.setColor(QPalette::BrightText, Qt::red);
        darkPalette.setColor(QPalette::Link, QColor(33, 150, 243));
        darkPalette.setColor(QPalette::Highlight, QColor(21, 101, 192));
        darkPalette.setColor(QPalette::HighlightedText, Qt::white);
        darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(100, 100, 100));
        darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(100, 100, 100));
        a.setPalette(darkPalette);

        // 기본 폰트
        QFont defaultFont("Segoe UI", 9);
        a.setFont(defaultFont);

        MainWindow *w = nullptr;
        try {
            w = new MainWindow();
            w->show();
            int result = a.exec();
            delete w;
            return result;
        } catch (...) {
            if (w) delete w;
            throw;
        }
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr, "치명적 오류", 
            QString("프로그램 실행 중 오류가 발생했습니다:\n%1").arg(e.what()));
        return -1;
    } catch (...) {
        QMessageBox::critical(nullptr, "치명적 오류", 
            "알 수 없는 오류가 발생했습니다.");
        return -1;
    }
}
