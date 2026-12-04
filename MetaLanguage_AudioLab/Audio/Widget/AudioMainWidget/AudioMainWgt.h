#pragma once

#include <QWidget>
#include "./ui_AudioMainWgt.h"
#include <Audio/Widget/LoadAudioFileWgt/LoadAudioFileWgt.h>
//#include <Audio/Widget/STFTWgt/STFTWgt.h>

class AudioMainWgt : public QWidget
{
	Q_OBJECT

public:
	AudioMainWgt(QWidget *parent = nullptr);
	~AudioMainWgt();


private:
	Ui::AudioMainWgtClass ui;

	LoadAudioFileWgt* m_pLoadAudioFileWgt = nullptr;
	//STFTWgt* m_pSTFTWgt = nullptr;

};
