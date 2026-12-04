/********************************************************************************
** Form generated from reading UI file 'AudioMainWgt.ui'
**
** Created by: Qt User Interface Compiler version 6.12.1
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_AUDIOMAINWGT_H
#define UI_AUDIOMAINWGT_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_AudioMainWgtClass
{
public:
    QVBoxLayout *verticalLayout;
    QTabWidget *tabWidget;
    QWidget *tab_AudiofileOpen;
    QVBoxLayout *VLayout_AudioFileOpenTab;
    QWidget *tab_STFT;
    QVBoxLayout *VLayout_STFT;

    void setupUi(QWidget *AudioMainWgtClass)
    {
        if (AudioMainWgtClass->objectName().isEmpty())
            AudioMainWgtClass->setObjectName("AudioMainWgtClass");
        AudioMainWgtClass->resize(1341, 840);
        verticalLayout = new QVBoxLayout(AudioMainWgtClass);
        verticalLayout->setSpacing(6);
        verticalLayout->setContentsMargins(11, 11, 11, 11);
        verticalLayout->setObjectName("verticalLayout");
        tabWidget = new QTabWidget(AudioMainWgtClass);
        tabWidget->setObjectName("tabWidget");
        tab_AudiofileOpen = new QWidget();
        tab_AudiofileOpen->setObjectName("tab_AudiofileOpen");
        VLayout_AudioFileOpenTab = new QVBoxLayout(tab_AudiofileOpen);
        VLayout_AudioFileOpenTab->setSpacing(6);
        VLayout_AudioFileOpenTab->setContentsMargins(11, 11, 11, 11);
        VLayout_AudioFileOpenTab->setObjectName("VLayout_AudioFileOpenTab");
        tabWidget->addTab(tab_AudiofileOpen, QString());
        tab_STFT = new QWidget();
        tab_STFT->setObjectName("tab_STFT");
        VLayout_STFT = new QVBoxLayout(tab_STFT);
        VLayout_STFT->setSpacing(6);
        VLayout_STFT->setContentsMargins(11, 11, 11, 11);
        VLayout_STFT->setObjectName("VLayout_STFT");
        tabWidget->addTab(tab_STFT, QString());

        verticalLayout->addWidget(tabWidget);


        retranslateUi(AudioMainWgtClass);

        tabWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(AudioMainWgtClass);
    } // setupUi

    void retranslateUi(QWidget *AudioMainWgtClass)
    {
        AudioMainWgtClass->setWindowTitle(QCoreApplication::translate("AudioMainWgtClass", "AudioMainWgt", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab_AudiofileOpen), QCoreApplication::translate("AudioMainWgtClass", "\346\226\207\344\273\266\345\257\274\345\205\245", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tab_STFT), QCoreApplication::translate("AudioMainWgtClass", "STFT", nullptr));
    } // retranslateUi

};

namespace Ui {
    class AudioMainWgtClass: public Ui_AudioMainWgtClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_AUDIOMAINWGT_H
