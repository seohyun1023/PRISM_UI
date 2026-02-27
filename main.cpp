#include "mainwindow.h"
#include "ui/common/ThemeManager.h"

#include <QApplication>
#include <QFont>
#include <QPalette>
#include <QColor>
#include <QMessageBox>
#include <QSettings>
#include <exception>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    try {
        // 테마 설정 로드 및 적용
        ThemeManager& theme = ThemeManager::instance();
        theme.loadSettings();
        a.setPalette(theme.getPalette());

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
